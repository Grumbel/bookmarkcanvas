#pragma once

#include <QGraphicsView>
#include <QGraphicsScene>
#include <QMainWindow>
#include <QHash>
#include <QAction>
#include "BookmarkItem.h"
#include "NoteItem.h"
#include "ThumbnailGenerator.h"
#include "BrowserSource.h"

// The endless / infinite canvas. Bookmarks (BookmarkItem) live in a very
// large QGraphicsScene; panning and zooming give the illusion of an
// unbounded surface.
class CanvasView : public QGraphicsView
{
    Q_OBJECT
public:
    explicit CanvasView(BrowserSource *browserSource, QWidget *parent = nullptr);

    void setDefaultCropMode(CropMode mode) { m_defaultCropMode = mode; }
    void loadFromDisk();
    void saveToDisk();

    bool hasItems() const { return !m_items.isEmpty() || !m_notes.isEmpty(); }

public slots:
    void zoomIn();
    void zoomOut();
    void zoomToFit();       // fit everything on the canvas in the viewport
    void zoomToSelection(); // fit just the selected item(s)
    void actualSize();      // reset to 100%
    void addNoteAtCenter(); // used by the "New Note" menu/toolbar action
    void deleteSelected();
    void selectAll();

signals:
    void selectionAvailable(bool hasSelection); // for enabling "Zoom to Selection" / "Delete"

protected:
    void dragEnterEvent(QDragEnterEvent *event) override;
    void dragMoveEvent(QDragMoveEvent *event) override;
    void dropEvent(QDropEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void contextMenuEvent(QContextMenuEvent *event) override;

private slots:
    void onThumbnailReady(QString id, QString outputPath, bool success, QString usedBrowser);
    void onBookmarkOpenRequested(const QString &url, const QString &browserCmd);
    void onBookmarkGeometryEdited();
    void onNoteGeometryEdited();
    void onNoteRemoveRequested(NoteItem *note);

private:
    struct PendingUrl { QString url; QString title; };
    QVector<PendingUrl> extractUrls(const class QMimeData *mime) const;
    void addBookmark(const QString &url, const QString &title, const QString &browserCmd,
                      QPointF scenePos, const QString &id = QString(),
                      const QString &existingThumb = QString(), CropMode mode = CropMode::Crop4x3,
                      QSizeF size = QSizeF(240, 200));
    NoteItem *addNote(const QString &text, const QColor &color, QPointF scenePos,
                       const QString &id = QString(), QSizeF size = QSizeF(200, 160),
                       qreal fontPointSize = 12.0);
    void openUrl(const QString &url, const QString &browserCmd);
    static QString newId();
    void zoomByFactor(double factor);
    void zoomToRect(const QRectF &sceneRect);
    QRectF allItemsBoundingRect() const;

    QGraphicsScene *m_scene;
    ThumbnailGenerator *m_thumbGen;
    BrowserSource *m_browserSource; // not owned
    CropMode m_defaultCropMode = CropMode::Crop4x3;
    QHash<QString, BookmarkItem *> m_items; // id -> item
    QHash<QString, NoteItem *> m_notes;     // id -> note

    bool m_panning = false;
    QPoint m_lastPanPoint;
};

// QMainWindow shell: standard menu bar + toolbar (zoom tools, note/bookmark
// display options) wrapped around the CanvasView.
class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    MainWindow();

protected:
    void closeEvent(QCloseEvent *event) override;

private:
    void buildMenusAndToolbar();
    void showAbout();

    CanvasView *m_canvas;
    BrowserSource *m_browserSource;
    QAction *m_zoomToSelectionAct = nullptr;
    QAction *m_deleteAct = nullptr;
};
