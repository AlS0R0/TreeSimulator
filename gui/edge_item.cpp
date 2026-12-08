#include "edge_item.h"

#include <QPainter>

EdgeItem::EdgeItem(const QPointF& from, const QPointF& to, QGraphicsItem* parent)
    : QGraphicsObject(parent), from_(from), to_(to) {
    setZValue(1);
}

QRectF EdgeItem::boundingRect() const {
    return QRectF(from_, to_).normalized().adjusted(-2, -2, 2, 2);
}

void EdgeItem::paint(QPainter* painter, const QStyleOptionGraphicsItem*,
                     QWidget*) {
    painter->setRenderHint(QPainter::Antialiasing);
    painter->setPen(QPen(QColor(170, 215, 255, 170), 2));
    painter->drawLine(from_, to_);
}