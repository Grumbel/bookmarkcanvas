#pragma once

#include <QGraphicsObject>
#include <QGraphicsTextItem>
#include <QColor>
#include <QString>

class NoteItem;

// Child text item that does the actual inline editing. Kept as a thin
// subclass (not a QObject) purely so we can hook focusOutEvent/keyPressEvent
// and tell the owning NoteItem when editing starts/stops.
class NoteTextItem : public QGraphicsTextItem
{
public:
    explicit NoteTextItem(NoteItem *owner, QGraphicsItem *parent = nullptr);

protected:
    void focusOutEvent(QFocusEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;

private:
    NoteItem *m_owner;
};

// A freeform sticky note: movable, resizable, double-click to edit text,
// right-click to change color or remove.
class NoteItem : public QGraphicsObject
{
    Q_OBJECT
public:
    explicit NoteItem(QString id, QString text, QColor color, qreal fontPointSize = 12.0,
                       QGraphicsItem *parent = nullptr);

    enum { Type = UserType + 2 };
    int type() const override { return Type; }

    QRectF boundingRect() const override;
    void paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget) override;

    const QString &id() const { return m_id; }
    QString text() const;
    QColor color() const { return m_color; }
    QSizeF size() const { return m_size; }
    qreal fontPointSize() const { return m_fontPointSize; }

    void setSize(QSizeF s);
    void setColor(const QColor &c);
    void setFontPointSize(qreal pts);

    void startEditing();
    void finishEditing(); // called by NoteTextItem when it loses focus

signals:
    void geometryEdited();
    void removeRequested(NoteItem *self);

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
    bool inFontHandle(const QPointF &pos) const;
    QRectF handleRect() const;      // bottom-right: resizes the note's box
    QRectF fontHandleRect() const;  // bottom-left: resizes the text only
    void layoutTextItem();

    QString m_id;
    QColor m_color;
    QSizeF m_size;
    qreal m_fontPointSize;
    NoteTextItem *m_textItem;

    bool m_resizing = false;
    QPointF m_resizeStartMouse;
    QSizeF m_resizeStartSize;

    bool m_fontResizing = false;
    QPointF m_fontResizeStartMouse;
    qreal m_fontResizeStartSize = 0;

    static constexpr qreal kHandleSize = 16.0;
    static constexpr qreal kPadding = 10.0;
    static constexpr qreal kMinWidth = 90.0;
    static constexpr qreal kMinHeight = 70.0;
    static constexpr qreal kMinFontSize = 6.0;
    static constexpr qreal kMaxFontSize = 96.0;
};
