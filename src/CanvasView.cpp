#include "CanvasView.h"
#include "BookmarkStore.h"
#include "Icons.h"

#include <QMimeData>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QWheelEvent>
#include <QKeyEvent>
#include <QScrollBar>
#include <QUuid>
#include <QProcess>
#include <QDesktopServices>
#include <QUrl>
#include <QToolBar>
#include <QSize>
#include <QMessageBox>
#include <QCloseEvent>
#include <QMenuBar>
#include <QMenu>
#include <QIcon>
#include <QActionGroup>
#include <QStatusBar>
#include <QRegularExpression>
#include <QCloseEvent>
#include <QStandardPaths>
#include <QApplication>
#include <QFile>
#include <QMenu>
#include <QContextMenuEvent>
#include <QColor>
#include <cmath>

// ---------------------------------------------------------------- CanvasView

CanvasView::CanvasView(BrowserSource *browserSource, QWidget *parent)
    : QGraphicsView(parent)
    , m_scene(new QGraphicsScene(this))
    , m_thumbGen(new ThumbnailGenerator(this))
    , m_browserSource(browserSource)
{
    // A huge (but finite) scene rect gives the practical feel of an endless canvas.
    m_scene->setSceneRect(-100000, -100000, 200000, 200000);
    setScene(m_scene);
    centerOn(0, 0);

    setAcceptDrops(true);
    setRenderHint(QPainter::Antialiasing, true);
    setRenderHint(QPainter::SmoothPixmapTransform, true);
    setTransformationAnchor(QGraphicsView::AnchorUnderMouse);
    setResizeAnchor(QGraphicsView::AnchorUnderMouse);
    setDragMode(QGraphicsView::RubberBandDrag);
    setBackgroundBrush(QColor(24, 24, 27));
    setViewportUpdateMode(QGraphicsView::SmartViewportUpdate);

    connect(m_thumbGen, &ThumbnailGenerator::thumbnailReady, this, &CanvasView::onThumbnailReady);
    connect(m_scene, &QGraphicsScene::selectionChanged, this, [this]() {
        emit selectionAvailable(!m_scene->selectedItems().isEmpty());
    });
}

QString CanvasView::newId()
{
    return QUuid::createUuid().toString(QUuid::WithoutBraces);
}

QVector<CanvasView::PendingUrl> CanvasView::extractUrls(const QMimeData *mime) const
{
    QVector<PendingUrl> result;

    // Firefox/Chromium both emit this pseudo-standard type for link drags:
    // UTF-16 text "URL\nTITLE". It's the richest source we have, so prefer it.
    if (mime->formats().contains("text/x-moz-url")) {
        QByteArray raw = mime->data("text/x-moz-url");
        QString decoded = QString::fromUtf16(reinterpret_cast<const char16_t *>(raw.constData()),
                                              raw.size() / 2);
        QStringList lines = decoded.split('\n', Qt::SkipEmptyParts);
        if (!lines.isEmpty()) {
            PendingUrl pu;
            pu.url = lines[0].trimmed();
            pu.title = lines.size() > 1 ? lines[1].trimmed() : pu.url;
            if (!pu.url.isEmpty()) {
                result.append(pu);
                return result;
            }
        }
    }

    if (mime->hasUrls()) {
        QString htmlTitle;
        if (mime->hasHtml()) {
            // Very light-weight tag stripping just to guess a title from <a>text</a>.
            QString html = mime->html();
            static const QRegularExpression tagRe("<[^>]*>");
            QString stripped = html.remove(tagRe).trimmed();
            if (!stripped.isEmpty() && stripped.size() < 200)
                htmlTitle = stripped;
        }
        for (const QUrl &u : mime->urls()) {
            if (!u.isValid() || u.scheme().isEmpty())
                continue;
            PendingUrl pu;
            pu.url = u.toString();
            pu.title = !htmlTitle.isEmpty() ? htmlTitle : (u.host() + u.path());
            result.append(pu);
        }
        if (!result.isEmpty())
            return result;
    }

    if (mime->hasText()) {
        QString text = mime->text().trimmed();
        QUrl u(text);
        if (u.isValid() && !u.scheme().isEmpty()) {
            PendingUrl pu;
            pu.url = text;
            pu.title = u.host() + u.path();
            result.append(pu);
        }
    }

    return result;
}

void CanvasView::dragEnterEvent(QDragEnterEvent *event)
{
    if (!extractUrls(event->mimeData()).isEmpty())
        event->acceptProposedAction();
    else
        QGraphicsView::dragEnterEvent(event);
}

void CanvasView::dragMoveEvent(QDragMoveEvent *event)
{
    if (!extractUrls(event->mimeData()).isEmpty())
        event->acceptProposedAction();
    else
        QGraphicsView::dragMoveEvent(event);
}

void CanvasView::dropEvent(QDropEvent *event)
{
    QVector<PendingUrl> urls = extractUrls(event->mimeData());
    if (urls.isEmpty()) {
        QGraphicsView::dropEvent(event);
        return;
    }

    // The XDND source window (captured by BrowserSource while the drag was
    // hovering) tells us which browser this bookmark came from.
    QString browserCmd = m_browserSource ? m_browserSource->lastDragSourceBrowser() : QString();

    QPointF dropScenePos = mapToScene(event->position().toPoint());
    qreal offset = 0;
    for (const PendingUrl &pu : urls) {
        addBookmark(pu.url, pu.title, browserCmd, dropScenePos + QPointF(offset, offset));
        offset += 24; // fan out multiple links dropped at once so they don't fully overlap
    }
    event->acceptProposedAction();
    saveToDisk();
}

void CanvasView::addBookmark(const QString &url, const QString &title, const QString &browserCmd,
                              QPointF scenePos, const QString &idIn, const QString &existingThumb,
                              CropMode mode, QSizeF size)
{
    const QString id = idIn.isEmpty() ? newId() : idIn;
    const QString thumbPath = existingThumb.isEmpty()
                                   ? (BookmarkStore::thumbnailsDir() + "/" + id + ".png")
                                   : existingThumb;

    auto *item = new BookmarkItem(id, url, title, browserCmd, thumbPath, mode);
    item->setSize(size);
    item->setPos(scenePos);
    m_scene->addItem(item);
    m_items.insert(id, item);

    connect(item, &BookmarkItem::openRequested, this, &CanvasView::onBookmarkOpenRequested);
    connect(item, &BookmarkItem::geometryEdited, this, &CanvasView::onBookmarkGeometryEdited);

    bool needsGeneration = existingThumb.isEmpty() || !QFile::exists(existingThumb);
    if (needsGeneration)
        m_thumbGen->enqueue(id, url, browserCmd, thumbPath);
}

NoteItem *CanvasView::addNote(const QString &text, const QColor &color, QPointF scenePos,
                               const QString &idIn, QSizeF size, qreal fontPointSize)
{
    const QString id = idIn.isEmpty() ? newId() : idIn;
    auto *note = new NoteItem(id, text, color, fontPointSize);
    note->setSize(size);
    note->setPos(scenePos);
    m_scene->addItem(note);
    m_notes.insert(id, note);

    connect(note, &NoteItem::geometryEdited, this, &CanvasView::onNoteGeometryEdited);
    connect(note, &NoteItem::removeRequested, this, &CanvasView::onNoteRemoveRequested);

    return note;
}

void CanvasView::onNoteGeometryEdited()
{
    saveToDisk();
}

void CanvasView::onNoteRemoveRequested(NoteItem *note)
{
    if (!note)
        return;
    m_notes.remove(note->id());
    m_scene->removeItem(note);
    note->deleteLater();
    saveToDisk();
}

void CanvasView::onThumbnailReady(QString id, QString outputPath, bool success, QString usedBrowser)
{
    Q_UNUSED(usedBrowser);
    if (!success)
        return;
    if (BookmarkItem *item = m_items.value(id, nullptr))
        item->reloadThumbnail(outputPath);
    saveToDisk();
}

void CanvasView::openUrl(const QString &url, const QString &browserCmd)
{
    if (!browserCmd.isEmpty()) {
        QString exe = QStandardPaths::findExecutable(browserCmd);
        if (!exe.isEmpty()) {
            QProcess::startDetached(exe, {url});
            return;
        }
    }
    // Unknown / unavailable source browser: fall back to the system default handler.
    QDesktopServices::openUrl(QUrl(url));
}

void CanvasView::onBookmarkOpenRequested(const QString &url, const QString &browserCmd)
{
    openUrl(url, browserCmd);
}

void CanvasView::onBookmarkGeometryEdited()
{
    saveToDisk();
}

void CanvasView::loadFromDisk()
{
    const CanvasData data = BookmarkStore::load();
    for (const BookmarkRecord &r : data.bookmarks)
        addBookmark(r.url, r.title, r.browserCmd, r.pos, r.id, r.thumbnailPath, r.cropMode, r.size);
    for (const NoteRecord &r : data.notes)
        addNote(r.text, r.color, r.pos, r.id, r.size, r.fontPointSize);
}

void CanvasView::saveToDisk()
{
    CanvasData data;
    data.bookmarks.reserve(m_items.size());
    for (auto it = m_items.constBegin(); it != m_items.constEnd(); ++it) {
        BookmarkItem *item = it.value();
        if (!item)
            continue;
        BookmarkRecord r;
        r.id = item->id();
        r.url = item->url();
        r.title = item->title();
        r.browserCmd = item->browserCmd();
        r.thumbnailPath = item->thumbnailPath();
        r.cropMode = item->cropMode();
        r.pos = item->pos();
        r.size = item->size();
        data.bookmarks.append(r);
    }
    data.notes.reserve(m_notes.size());
    for (auto it = m_notes.constBegin(); it != m_notes.constEnd(); ++it) {
        NoteItem *note = it.value();
        if (!note)
            continue;
        NoteRecord r;
        r.id = note->id();
        r.text = note->text();
        r.color = note->color();
        r.fontPointSize = note->fontPointSize();
        r.pos = note->pos();
        r.size = note->size();
        data.notes.append(r);
    }
    BookmarkStore::save(data);
}

void CanvasView::wheelEvent(QWheelEvent *event)
{
    double factor = std::pow(1.0015, event->angleDelta().y());
    double newScale = transform().m11() * factor;
    if (newScale < 0.05 || newScale > 8.0) {
        event->accept();
        return;
    }
    scale(factor, factor);
    event->accept();
}

void CanvasView::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::MiddleButton) {
        m_panning = true;
        m_lastPanPoint = event->pos();
        setCursor(Qt::ClosedHandCursor);
        event->accept();
        return;
    }
    QGraphicsView::mousePressEvent(event);
}

void CanvasView::mouseMoveEvent(QMouseEvent *event)
{
    if (m_panning) {
        QPoint delta = event->pos() - m_lastPanPoint;
        m_lastPanPoint = event->pos();
        horizontalScrollBar()->setValue(horizontalScrollBar()->value() - delta.x());
        verticalScrollBar()->setValue(verticalScrollBar()->value() - delta.y());
        event->accept();
        return;
    }
    QGraphicsView::mouseMoveEvent(event);
}

void CanvasView::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() == Qt::MiddleButton && m_panning) {
        m_panning = false;
        setCursor(Qt::ArrowCursor);
        event->accept();
        return;
    }
    QGraphicsView::mouseReleaseEvent(event);
}

void CanvasView::contextMenuEvent(QContextMenuEvent *event)
{
    // Let items (bookmarks/notes) handle the click first - QGraphicsView
    // forwards it to whatever's under the cursor via the scene.
    QGraphicsView::contextMenuEvent(event);
    if (event->isAccepted())
        return;

    // Nothing under the cursor: this is a click on empty canvas.
    const QPointF scenePos = mapToScene(event->pos());
    QMenu menu;
    QAction *addNoteAct = menu.addAction("Add sticky note");
    QAction *chosen = menu.exec(event->globalPos());
    if (chosen == addNoteAct) {
        NoteItem *note = addNote(QString(), QColor("#FFE08A"), scenePos);
        note->startEditing();
        saveToDisk();
    }
}

void CanvasView::keyPressEvent(QKeyEvent *event)
{
    if (event->key() == Qt::Key_Delete || event->key() == Qt::Key_Backspace) {
        deleteSelected();
        event->accept();
        return;
    }
    if (event->matches(QKeySequence::ZoomIn)) {
        zoomIn();
        event->accept();
        return;
    }
    if (event->matches(QKeySequence::ZoomOut)) {
        zoomOut();
        event->accept();
        return;
    }
    if (event->modifiers() & Qt::ControlModifier && event->key() == Qt::Key_0) {
        actualSize();
        event->accept();
        return;
    }
    if (event->matches(QKeySequence::SelectAll)) {
        selectAll();
        event->accept();
        return;
    }
    QGraphicsView::keyPressEvent(event);
}

// -------------------------------------------------------------- Zoom / edit

void CanvasView::zoomByFactor(double factor)
{
    double newScale = transform().m11() * factor;
    if (newScale < 0.05 || newScale > 8.0)
        return;
    scale(factor, factor);
}

void CanvasView::zoomIn()
{
    zoomByFactor(1.25);
}

void CanvasView::zoomOut()
{
    zoomByFactor(1.0 / 1.25);
}

void CanvasView::actualSize()
{
    resetTransform();
}

QRectF CanvasView::allItemsBoundingRect() const
{
    QRectF r;
    for (BookmarkItem *item : m_items) {
        if (item)
            r = r.united(item->sceneBoundingRect());
    }
    for (NoteItem *note : m_notes) {
        if (note)
            r = r.united(note->sceneBoundingRect());
    }
    return r;
}

void CanvasView::zoomToRect(const QRectF &sceneRect)
{
    if (sceneRect.isEmpty())
        return;
    // Pad a little so the fitted content isn't flush against the viewport edge.
    const qreal margin = qMax(sceneRect.width(), sceneRect.height()) * 0.08 + 20.0;
    fitInView(sceneRect.adjusted(-margin, -margin, margin, margin), Qt::KeepAspectRatio);
}

void CanvasView::zoomToFit()
{
    QRectF r = allItemsBoundingRect();
    if (r.isEmpty())
        return;
    zoomToRect(r);
}

void CanvasView::zoomToSelection()
{
    QRectF r;
    for (QGraphicsItem *gi : m_scene->selectedItems())
        r = r.united(gi->sceneBoundingRect());
    if (r.isEmpty())
        return; // nothing selected - caller should have this action disabled
    zoomToRect(r);
}

void CanvasView::addNoteAtCenter()
{
    QPointF centerScene = mapToScene(viewport()->rect().center());
    NoteItem *note = addNote(QString(), QColor("#FFE08A"), centerScene);
    note->startEditing();
    saveToDisk();
}

void CanvasView::deleteSelected()
{
    const QList<QGraphicsItem *> selected = m_scene->selectedItems();
    bool removedAny = false;
    for (QGraphicsItem *gi : selected) {
        if (auto *bi = qgraphicsitem_cast<BookmarkItem *>(gi)) {
            m_items.remove(bi->id());
            m_scene->removeItem(bi);
            bi->deleteLater();
            removedAny = true;
        } else if (auto *ni = qgraphicsitem_cast<NoteItem *>(gi)) {
            m_notes.remove(ni->id());
            m_scene->removeItem(ni);
            ni->deleteLater();
            removedAny = true;
        }
    }
    if (removedAny)
        saveToDisk();
}

void CanvasView::selectAll()
{
    for (QGraphicsItem *item : m_scene->items())
        item->setSelected(true);
}

// ---------------------------------------------------------------- MainWindow

MainWindow::MainWindow()
{
    m_browserSource = new BrowserSource();
    qApp->installNativeEventFilter(m_browserSource);

    m_canvas = new CanvasView(m_browserSource, this);
    setCentralWidget(m_canvas);
    setWindowTitle("Bookmark Canvas");
    resize(1400, 900);

    buildMenusAndToolbar();

    statusBar()->showMessage(
        "Drag links here to bookmark them  ·  double-click to reopen  ·  "
        "drag to move  ·  corner handle to resize  ·  right-click for options  ·  "
        "middle-drag to pan  ·  wheel to zoom");

    m_canvas->loadFromDisk();
}

void MainWindow::buildMenusAndToolbar()
{
    // ---- File menu ----
    QMenu *fileMenu = menuBar()->addMenu("&File");
    QAction *newNoteAct = fileMenu->addAction(Icons::action("note", "note"), "New &Note");
    newNoteAct->setShortcut(QKeySequence(QStringLiteral("Ctrl+N")));
    newNoteAct->setToolTip(QStringLiteral("Add a sticky note at the center of the view"));
    newNoteAct->setStatusTip(newNoteAct->toolTip());
    connect(newNoteAct, &QAction::triggered, m_canvas, &CanvasView::addNoteAtCenter);

    fileMenu->addSeparator();
    QAction *saveAct = fileMenu->addAction(Icons::action("document-save"), "&Save Now");
    saveAct->setShortcut(QKeySequence::Save);
    saveAct->setToolTip(QStringLiteral("Write the canvas to disk immediately"));
    saveAct->setStatusTip(saveAct->toolTip());
    connect(saveAct, &QAction::triggered, m_canvas, &CanvasView::saveToDisk);

    fileMenu->addSeparator();
    QAction *quitAct = fileMenu->addAction(Icons::action("application-exit"), "&Quit");
    quitAct->setShortcut(QKeySequence::Quit);
    quitAct->setToolTip(QStringLiteral("Quit Bookmark Canvas"));
    connect(quitAct, &QAction::triggered, this, &QWidget::close);

    // ---- Edit menu ----
    QMenu *editMenu = menuBar()->addMenu("&Edit");
    QAction *selectAllAct = editMenu->addAction(Icons::action("edit-select-all"), "Select &All");
    selectAllAct->setShortcut(QKeySequence::SelectAll);
    selectAllAct->setToolTip(QStringLiteral("Select every card and note"));
    connect(selectAllAct, &QAction::triggered, m_canvas, &CanvasView::selectAll);

    m_deleteAct = editMenu->addAction(Icons::action("edit-delete"), "&Delete Selected");
    m_deleteAct->setShortcut(QKeySequence::Delete);
    m_deleteAct->setEnabled(false);
    m_deleteAct->setToolTip(QStringLiteral("Remove the selected cards and notes"));
    m_deleteAct->setStatusTip(m_deleteAct->toolTip());
    connect(m_deleteAct, &QAction::triggered, m_canvas, &CanvasView::deleteSelected);

    // ---- View menu (zoom tools) ----
    QMenu *viewMenu = menuBar()->addMenu("&View");
    QAction *zoomInAct = viewMenu->addAction(Icons::action("zoom-in"), "Zoom &In");
    zoomInAct->setShortcut(QKeySequence::ZoomIn);
    zoomInAct->setToolTip(QStringLiteral("Zoom in (stepped)"));
    connect(zoomInAct, &QAction::triggered, m_canvas, &CanvasView::zoomIn);

    QAction *zoomOutAct = viewMenu->addAction(Icons::action("zoom-out"), "Zoom &Out");
    zoomOutAct->setShortcut(QKeySequence::ZoomOut);
    zoomOutAct->setToolTip(QStringLiteral("Zoom out (stepped)"));
    connect(zoomOutAct, &QAction::triggered, m_canvas, &CanvasView::zoomOut);

    QAction *actualSizeAct = viewMenu->addAction(Icons::action("zoom-original"), "&Actual Size (100%)");
    actualSizeAct->setShortcut(QKeySequence(QStringLiteral("Ctrl+0")));
    actualSizeAct->setToolTip(QStringLiteral("Reset zoom to 100%"));
    connect(actualSizeAct, &QAction::triggered, m_canvas, &CanvasView::actualSize);

    QAction *zoomFitAct = viewMenu->addAction(Icons::action("zoom-fit-best"), "Zoom to &Fit All");
    zoomFitAct->setShortcut(QKeySequence(QStringLiteral("Ctrl+9")));
    zoomFitAct->setToolTip(QStringLiteral("Fit every item in the viewport"));
    connect(zoomFitAct, &QAction::triggered, m_canvas, &CanvasView::zoomToFit);

    m_zoomToSelectionAct = viewMenu->addAction(Icons::action("zoom-select"), "Zoom to &Selection");
    m_zoomToSelectionAct->setShortcut(QKeySequence(QStringLiteral("Ctrl+8")));
    m_zoomToSelectionAct->setEnabled(false);
    m_zoomToSelectionAct->setToolTip(QStringLiteral("Fit the current selection in the viewport"));
    m_zoomToSelectionAct->setStatusTip(m_zoomToSelectionAct->toolTip());
    connect(m_zoomToSelectionAct, &QAction::triggered, m_canvas, &CanvasView::zoomToSelection);

    viewMenu->addSeparator();
    QAction *crop43Act = viewMenu->addAction(Icons::action("view-crop-4x3", "view-crop-4x3"),
                                             "New Bookmarks: &4:3 Crop");
    QAction *fullAct = viewMenu->addAction(Icons::action("view-full-page", "view-full-page"),
                                           "New Bookmarks: &Full Page");
    crop43Act->setCheckable(true);
    fullAct->setCheckable(true);
    crop43Act->setChecked(true);
    crop43Act->setToolTip(QStringLiteral("New bookmark cards use a 4:3 center crop of the screenshot"));
    fullAct->setToolTip(QStringLiteral("New bookmark cards show the full captured page (letterboxed)"));
    crop43Act->setStatusTip(crop43Act->toolTip());
    fullAct->setStatusTip(fullAct->toolTip());
    auto *group = new QActionGroup(this);
    group->addAction(crop43Act);
    group->addAction(fullAct);
    group->setExclusive(true);
    connect(crop43Act, &QAction::toggled, this, [this](bool on) {
        if (on) m_canvas->setDefaultCropMode(CropMode::Crop4x3);
    });
    connect(fullAct, &QAction::toggled, this, [this](bool on) {
        if (on) m_canvas->setDefaultCropMode(CropMode::FullPage);
    });

    // Selection-dependent actions follow the canvas's selection state.
    connect(m_canvas, &CanvasView::selectionAvailable, m_zoomToSelectionAct, &QAction::setEnabled);
    connect(m_canvas, &CanvasView::selectionAvailable, m_deleteAct, &QAction::setEnabled);

    // ---- Toolbar ----
    // Icon-only with tooltips keeps the bar compact; long labels (crop mode)
    // still appear in the View menu.
    QToolBar *tb = addToolBar(QStringLiteral("Main Toolbar"));
    tb->setObjectName(QStringLiteral("mainToolbar"));
    tb->setToolButtonStyle(Qt::ToolButtonIconOnly);
    tb->setIconSize(QSize(22, 22));
    tb->setMovable(false);
    tb->setFloatable(false);

    tb->addAction(newNoteAct);
    tb->addAction(saveAct);
    tb->addSeparator();
    tb->addAction(m_deleteAct);
    tb->addSeparator();
    tb->addAction(zoomInAct);
    tb->addAction(zoomOutAct);
    tb->addAction(actualSizeAct);
    tb->addAction(zoomFitAct);
    tb->addAction(m_zoomToSelectionAct);
    tb->addSeparator();
    tb->addAction(crop43Act);
    tb->addAction(fullAct);

    // ---- Help ----
    QMenu *helpMenu = menuBar()->addMenu("&Help");
    QAction *aboutAct = helpMenu->addAction(Icons::action("help-about"), "&About Bookmark Canvas");
    aboutAct->setToolTip(QStringLiteral("About this application"));
    connect(aboutAct, &QAction::triggered, this, &MainWindow::showAbout);

    const QIcon winIcon = Icons::application();
    if (!winIcon.isNull())
        setWindowIcon(winIcon);
}

void MainWindow::showAbout()
{
    const QString text =
        QStringLiteral("<h3>Bookmark Canvas %1</h3>"
                       "<p>An endless-canvas bookmark manager for Linux.</p>"
                       "<p>Drag links from your browser onto the canvas; they become "
                       "movable, resizable thumbnail cards. Sticky notes share the same "
                       "scene.</p>"
                       "<p>Source: <a href=\"https://github.com/Grumbel/bookmarkcanvas\">"
                       "github.com/Grumbel/bookmarkcanvas</a></p>"
                       "<p>License: MIT</p>")
            .arg(QApplication::applicationVersion());

    QMessageBox box(this);
    box.setWindowTitle(QStringLiteral("About Bookmark Canvas"));
    box.setTextFormat(Qt::RichText);
    box.setText(text);
    box.setIconPixmap(Icons::application().pixmap(64, 64));
    box.setStandardButtons(QMessageBox::Ok);
    box.exec();
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    if (m_canvas)
        m_canvas->saveToDisk();
    QMainWindow::closeEvent(event);
}
