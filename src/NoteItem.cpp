#include "NoteItem.h"

#include <QPainter>
#include <QGraphicsSceneMouseEvent>
#include <QGraphicsSceneHoverEvent>
#include <QGraphicsSceneContextMenuEvent>
#include <QGraphicsScene>
#include <QMenu>
#include <QKeyEvent>
#include <QTextCursor>

// -------------------------------------------------------------- NoteTextItem

NoteTextItem::NoteTextItem(NoteItem *owner, QGraphicsItem *parent)
    : QGraphicsTextItem(parent), m_owner(owner)
{
}

void NoteTextItem::focusOutEvent(QFocusEvent *event)
{
    QGraphicsTextItem::focusOutEvent(event);
    if (m_owner)
        m_owner->finishEditing();
}

void NoteTextItem::keyPressEvent(QKeyEvent *event)
{
    // Escape ends editing without needing to click away.
    if (event->key() == Qt::Key_Escape) {
        clearFocus();
        event->accept();
        return;
    }
    QGraphicsTextItem::keyPressEvent(event);
}

// -------------------------------------------------------------------- NoteItem

NoteItem::NoteItem(QString id, QString text, QColor color, QGraphicsItem *parent)
    : QGraphicsObject(parent)
    , m_id(std::move(id))
    , m_color(color.isValid() ? color : QColor("#FFE08A"))
    , m_size(200, 160)
{
    setFlag(ItemIsMovable, true);
    setFlag(ItemIsSelectable, true);
    setFlag(ItemSendsGeometryChanges, true);
    setAcceptHoverEvents(true);
    setAcceptedMouseButtons(Qt::LeftButton | Qt::RightButton);

    m_textItem = new NoteTextItem(this, this);
    m_textItem->setDefaultTextColor(QColor("#2b2b2b"));
    m_textItem->setPlainText(text);
    m_textItem->setTextInteractionFlags(Qt::NoTextInteraction);
    m_textItem->setFlag(ItemIsFocusable, true);
    QFont f = m_textItem->font();
    f.setPointSize(10);
    m_textItem->setFont(f);
    layoutTextItem();
}

QString NoteItem::text() const
{
    return m_textItem->toPlainText();
}

void NoteItem::setColor(const QColor &c)
{
    m_color = c;
    update();
}

void NoteItem::setSize(QSizeF s)
{
    prepareGeometryChange();
    m_size = QSizeF(qMax(s.width(), kMinWidth), qMax(s.height(), kMinHeight));
    layoutTextItem();
    update();
}

void NoteItem::layoutTextItem()
{
    m_textItem->setPos(kPadding, kPadding);
    m_textItem->setTextWidth(qMax(10.0, m_size.width() - 2 * kPadding));
}

QRectF NoteItem::boundingRect() const
{
    return QRectF(0, 0, m_size.width(), m_size.height());
}

QRectF NoteItem::handleRect() const
{
    return QRectF(m_size.width() - kHandleSize, m_size.height() - kHandleSize, kHandleSize, kHandleSize);
}

bool NoteItem::inResizeHandle(const QPointF &pos) const
{
    return handleRect().contains(pos);
}

void NoteItem::paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *)
{
    Q_UNUSED(option);
    painter->setRenderHint(QPainter::Antialiasing, true);

    QRectF r = boundingRect();

    // Subtle drop shadow, then the note card itself.
    painter->setPen(Qt::NoPen);
    painter->setBrush(QColor(0, 0, 0, 60));
    painter->drawRoundedRect(r.translated(2, 3), 4, 4);

    painter->setBrush(m_color);
    painter->drawRoundedRect(r, 4, 4);

    // A thin folded-corner accent so it visually reads as a "note".
    painter->setBrush(m_color.darker(115));
    QPolygonF fold;
    fold << QPointF(r.width() - 16, 0) << QPointF(r.width(), 0) << QPointF(r.width(), 16);
    painter->drawPolygon(fold);

    if (isSelected()) {
        painter->setPen(QPen(QColor(80, 160, 255), 2));
        painter->setBrush(Qt::NoBrush);
        painter->drawRoundedRect(r.adjusted(1, 1, -1, -1), 4, 4);
    }

    // Resize handle
    painter->setPen(Qt::NoPen);
    painter->setBrush(QColor(0, 0, 0, isSelected() ? 120 : 60));
    painter->drawEllipse(handleRect().adjusted(4, 4, -2, -2));
}

void NoteItem::hoverMoveEvent(QGraphicsSceneHoverEvent *event)
{
    setCursor(inResizeHandle(event->pos()) ? Qt::SizeFDiagCursor : Qt::ArrowCursor);
    QGraphicsObject::hoverMoveEvent(event);
}

void NoteItem::mousePressEvent(QGraphicsSceneMouseEvent *event)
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

void NoteItem::mouseMoveEvent(QGraphicsSceneMouseEvent *event)
{
    if (m_resizing) {
        QPointF delta = event->scenePos() - m_resizeStartMouse;
        setSize(QSizeF(m_resizeStartSize.width() + delta.x(), m_resizeStartSize.height() + delta.y()));
        event->accept();
        return;
    }
    QGraphicsObject::mouseMoveEvent(event);
}

void NoteItem::mouseReleaseEvent(QGraphicsSceneMouseEvent *event)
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

void NoteItem::mouseDoubleClickEvent(QGraphicsSceneMouseEvent *event)
{
    Q_UNUSED(event);
    startEditing();
}

void NoteItem::startEditing()
{
    setFlag(ItemIsMovable, false);
    m_textItem->setTextInteractionFlags(Qt::TextEditorInteraction);
    m_textItem->setFocus(Qt::MouseFocusReason);
    QTextCursor cursor = m_textItem->textCursor();
    cursor.select(QTextCursor::Document);
    m_textItem->setTextCursor(cursor);
}

void NoteItem::finishEditing()
{
    m_textItem->setTextInteractionFlags(Qt::NoTextInteraction);
    QTextCursor cursor = m_textItem->textCursor();
    cursor.clearSelection();
    m_textItem->setTextCursor(cursor);
    setFlag(ItemIsMovable, true);
    emit geometryEdited(); // persist the edited text
}

void NoteItem::contextMenuEvent(QGraphicsSceneContextMenuEvent *event)
{
    QMenu menu;
    QAction *editAct = menu.addAction("Edit text");
    menu.addSeparator();
    QMenu *colorMenu = menu.addMenu("Color");
    struct NamedColor { const char *name; const char *hex; };
    static const NamedColor colors[] = {
        {"Yellow", "#FFE08A"}, {"Pink", "#FFB3C6"}, {"Green", "#B7E8B0"},
        {"Blue", "#AFD8FF"}, {"Lavender", "#D9C2FF"},
    };
    QHash<QAction *, QColor> colorActions;
    for (const auto &c : colors) {
        QAction *a = colorMenu->addAction(c.name);
        colorActions.insert(a, QColor(c.hex));
    }
    menu.addSeparator();
    QAction *removeAct = menu.addAction("Remove note");

    QAction *chosen = menu.exec(event->screenPos());
    if (chosen == editAct) {
        startEditing();
    } else if (colorActions.contains(chosen)) {
        setColor(colorActions.value(chosen));
        emit geometryEdited();
    } else if (chosen == removeAct) {
        emit removeRequested(this);
    }
}

QVariant NoteItem::itemChange(GraphicsItemChange change, const QVariant &value)
{
    if (change == ItemPositionHasChanged)
        emit geometryEdited();
    return QGraphicsObject::itemChange(change, value);
}
