#include "BookmarkItem.h"

#include <QPainter>
#include <QGraphicsSceneMouseEvent>
#include <QGraphicsSceneHoverEvent>
#include <QGraphicsSceneContextMenuEvent>
#include <QMenu>
#include <QCursor>
#include <QFileInfo>
#include <QGraphicsScene>

BookmarkItem::BookmarkItem(QString id, QString url, QString title,
                            QString browserCmd, QString thumbnailPath,
                            CropMode cropMode, QGraphicsItem *parent)
    : QGraphicsObject(parent)
    , m_id(std::move(id))
    , m_url(std::move(url))
    , m_title(std::move(title))
    , m_browserCmd(std::move(browserCmd))
    , m_thumbnailPath(std::move(thumbnailPath))
    , m_cropMode(cropMode)
    , m_size(240, 200)
{
    setFlag(ItemIsMovable, true);
    setFlag(ItemIsSelectable, true);
    setFlag(ItemSendsGeometryChanges, true);
    setAcceptHoverEvents(true);
    setAcceptedMouseButtons(Qt::LeftButton | Qt::RightButton);
    if (!m_thumbnailPath.isEmpty() && QFileInfo::exists(m_thumbnailPath))
        m_pixmap.load(m_thumbnailPath);
}

void BookmarkItem::reloadThumbnail(const QString &path)
{
    m_thumbnailPath = path;
    m_pixmap = QPixmap();
    if (!path.isEmpty() && QFileInfo::exists(path))
        m_pixmap.load(path);
    update();
}

void BookmarkItem::setCropMode(CropMode mode)
{
    m_cropMode = mode;
    update();
}

void BookmarkItem::setSize(QSizeF s)
{
    prepareGeometryChange();
    m_size = QSizeF(qMax(s.width(), kMinWidth), qMax(s.height(), kMinHeight));
    update();
}

QRectF BookmarkItem::boundingRect() const
{
    return QRectF(0, 0, m_size.width(), m_size.height() + kTitleBarHeight);
}

QRectF BookmarkItem::handleRect() const
{
    return QRectF(m_size.width() - kHandleSize, m_size.height() + kTitleBarHeight - kHandleSize,
                  kHandleSize, kHandleSize);
}

bool BookmarkItem::inResizeHandle(const QPointF &pos) const
{
    return handleRect().contains(pos);
}

void BookmarkItem::paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *)
{
    Q_UNUSED(option);
    painter->setRenderHint(QPainter::Antialiasing, true);
    painter->setRenderHint(QPainter::SmoothPixmapTransform, true);

    const QRectF imgRect(0, 0, m_size.width(), m_size.height());
    const QRectF fullRect = boundingRect();

    // Card background / shadow-ish border
    painter->setPen(Qt::NoPen);
    painter->setBrush(QColor(30, 30, 34));
    painter->drawRoundedRect(fullRect, 6, 6);

    // Thumbnail area
    painter->save();
    painter->setClipRect(imgRect.adjusted(2, 2, -2, -2));
    if (!m_pixmap.isNull()) {
        if (m_cropMode == CropMode::Crop4x3) {
            // center-crop the source pixmap to the item's aspect ratio, fill the frame
            qreal targetAr = imgRect.width() / imgRect.height();
            QSizeF srcSize = m_pixmap.size();
            qreal srcAr = srcSize.width() / srcSize.height();
            QRect srcRect;
            if (srcAr > targetAr) {
                int w = int(srcSize.height() * targetAr);
                int x = (srcSize.width() - w) / 2;
                srcRect = QRect(x, 0, w, int(srcSize.height()));
            } else {
                int h = int(srcSize.width() / targetAr);
                int y = 0; // crop from top (keep page header visible)
                srcRect = QRect(0, y, int(srcSize.width()), h);
            }
            painter->drawPixmap(imgRect, m_pixmap, QRectF(srcRect));
        } else {
            // Full page: fit entire image inside frame, letterboxed
            QPixmap scaled = m_pixmap.scaled(imgRect.size().toSize(), Qt::KeepAspectRatio, Qt::SmoothTransformation);
            QPointF topLeft(imgRect.left() + (imgRect.width() - scaled.width()) / 2.0,
                             imgRect.top() + (imgRect.height() - scaled.height()) / 2.0);
            painter->fillRect(imgRect, QColor(20, 20, 22));
            painter->drawPixmap(topLeft, scaled);
        }
    } else {
        painter->fillRect(imgRect, QColor(50, 50, 55));
        painter->setPen(Qt::white);
        painter->drawText(imgRect, Qt::AlignCenter, "loading…");
    }
    painter->restore();

    // Title bar
    QRectF titleRect(0, m_size.height(), m_size.width(), kTitleBarHeight);
    painter->setBrush(QColor(45, 45, 50));
    painter->setPen(Qt::NoPen);
    painter->drawRect(titleRect);
    painter->setPen(Qt::white);
    QFont f = painter->font();
    f.setPointSize(9);
    painter->setFont(f);
    QString elided = painter->fontMetrics().elidedText(m_title.isEmpty() ? m_url : m_title,
                                                         Qt::ElideRight, int(titleRect.width() - 8));
    painter->drawText(titleRect.adjusted(6, 0, -4, 0), Qt::AlignVCenter | Qt::AlignLeft, elided);

    // Selection outline
    if (isSelected()) {
        painter->setPen(QPen(QColor(80, 160, 255), 2));
        painter->setBrush(Qt::NoBrush);
        painter->drawRoundedRect(fullRect.adjusted(1, 1, -1, -1), 6, 6);
    }

    // Resize handle
    painter->setPen(Qt::NoPen);
    painter->setBrush(QColor(80, 160, 255, isSelected() ? 220 : 90));
    QRectF hr = handleRect().adjusted(4, 4, -2, -2);
    painter->drawEllipse(hr);
}

void BookmarkItem::hoverMoveEvent(QGraphicsSceneHoverEvent *event)
{
    if (inResizeHandle(event->pos()))
        setCursor(Qt::SizeFDiagCursor);
    else
        setCursor(Qt::ArrowCursor);
    QGraphicsObject::hoverMoveEvent(event);
}

void BookmarkItem::mousePressEvent(QGraphicsSceneMouseEvent *event)
{
    if (event->button() == Qt::LeftButton && inResizeHandle(event->pos())) {
        m_resizing = true;
        m_resizeStartMouse = event->scenePos();
        m_resizeStartSize = m_size;
        event->accept();
        return;
    }
    QGraphicsObject::mousePressEvent(event);
}

void BookmarkItem::mouseMoveEvent(QGraphicsSceneMouseEvent *event)
{
    if (m_resizing) {
        QPointF delta = event->scenePos() - m_resizeStartMouse;
        QSizeF newSize(m_resizeStartSize.width() + delta.x(), m_resizeStartSize.height() + delta.y());
        setSize(newSize);
        event->accept();
        return;
    }
    QGraphicsObject::mouseMoveEvent(event);
}

void BookmarkItem::mouseReleaseEvent(QGraphicsSceneMouseEvent *event)
{
    if (m_resizing) {
        m_resizing = false;
        emit geometryEdited();
        event->accept();
        return;
    }
    QGraphicsObject::mouseReleaseEvent(event);
    emit geometryEdited();
}

void BookmarkItem::mouseDoubleClickEvent(QGraphicsSceneMouseEvent *event)
{
    Q_UNUSED(event);
    emit openRequested(m_url, m_browserCmd);
}

void BookmarkItem::contextMenuEvent(QGraphicsSceneContextMenuEvent *event)
{
    QMenu menu;
    QAction *crop43 = menu.addAction("Display: cropped 4:3");
    QAction *cropFull = menu.addAction("Display: full page");
    crop43->setCheckable(true);
    cropFull->setCheckable(true);
    crop43->setChecked(m_cropMode == CropMode::Crop4x3);
    cropFull->setChecked(m_cropMode == CropMode::FullPage);
    menu.addSeparator();
    QAction *openAct = menu.addAction("Open bookmark");
    menu.addSeparator();
    QAction *removeAct = menu.addAction("Remove");

    QAction *chosen = menu.exec(event->screenPos());
    if (chosen == crop43) {
        setCropMode(CropMode::Crop4x3);
        emit geometryEdited();
    } else if (chosen == cropFull) {
        setCropMode(CropMode::FullPage);
        emit geometryEdited();
    } else if (chosen == openAct) {
        emit openRequested(m_url, m_browserCmd);
    } else if (chosen == removeAct) {
        emit geometryEdited(); // owner checks scene() == nullptr after delete; handled in CanvasView
        if (scene()) scene()->removeItem(this);
        deleteLater();
    }
}

QVariant BookmarkItem::itemChange(GraphicsItemChange change, const QVariant &value)
{
    if (change == ItemPositionHasChanged) {
        emit geometryEdited();
    }
    return QGraphicsObject::itemChange(change, value);
}
