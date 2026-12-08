#pragma once

#include <QGraphicsObject>
#include <QPointF>

class EdgeItem : public QGraphicsObject {
    Q_OBJECT

public:
    EdgeItem(const QPointF& from, const QPointF& to,
             QGraphicsItem* parent = nullptr);

    QRectF boundingRect() const override;
    void paint(QPainter* painter, const QStyleOptionGraphicsItem* option,
               QWidget* widget) override;

private:
    QPointF from_;
    QPointF to_;
};