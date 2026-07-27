#pragma once

#include <QGraphicsObject>
#include <QPixmap>
#include <QString>

// How the full-page screenshot is displayed inside the item's frame.
enum class CropMode {
    Crop4x3,   // center-cropped to a 4:3 rectangle
    FullPage   // entire captured page, letterboxed to fit the frame
};

class BookmarkItem : public QGraphicsObject
{
    Q_OBJECT
public:
    explicit BookmarkItem(QString id, QString url, QString title,
                           QString browserCmd, QString thumbnailPath,
                           CropMode cropMode, QGraphicsItem *parent = nullptr);

    enum { Type = UserType + 1 };
    int type() const override { return Type; }

    QRectF boundingRect() const override;
    void paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget) override;

    const QString &id() const { return m_id; }
    const QString &url() const { return m_url; }
    const QString &title() const { return m_title; }
    const QString &browserCmd() const { return m_browserCmd; }
    const QString &thumbnailPath() const { return m_thumbnailPath; }
    CropMode cropMode() const { return m_cropMode; }
    QSizeF size() const { return m_size; }

    void setCropMode(CropMode mode);
    void reloadThumbnail(const QString &path);
    void setSize(QSizeF s);

signals:
    void openRequested(const QString &url, const QString &browserCmd);
    void geometryEdited();     // moved or resized -> ask owner to persist
    void cropModeChangeRequested(BookmarkItem *item); // right-click menu request

protected:
    void mousePressEvent(QGraphicsSceneMouseEvent *event) override;
    void mouseMoveEvent(QGraphicsSceneMouseEvent *event) override;
    void mouseReleaseEvent(QGraphicsSceneMouseEvent *event) override;
    void mouseDoubleClickEvent(QGraphicsSceneMouseEvent *event) override;
    void hoverMoveEvent(QGraphicsSceneHoverEvent *event) override;
    void contextMenuEvent(QGraphicsSceneContextMenuEvent *event) override;
    QVariant itemChange(GraphicsItemChange change, const QVariant &value) override;

private:
    bool inResizeHandle(const QPointF &pos) const;
    QRectF handleRect() const;

    QString m_id;
    QString m_url;
    QString m_title;
    QString m_browserCmd;
    QString m_thumbnailPath;
    CropMode m_cropMode;
    QPixmap m_pixmap;
    QSizeF m_size;

    bool m_resizing = false;
    QPointF m_resizeStartMouse;
    QSizeF m_resizeStartSize;

    static constexpr qreal kTitleBarHeight = 22.0;
    static constexpr qreal kHandleSize = 16.0;
    static constexpr qreal kMinWidth = 80.0;
    static constexpr qreal kMinHeight = 70.0;
};
