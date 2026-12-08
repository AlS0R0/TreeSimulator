#pragma once

#include <QGraphicsObject>

class SplashItem : public QGraphicsObject {
    Q_OBJECT

public:
    explicit SplashItem(double radius = 30, QGraphicsItem* parent = nullptr);

    QRectF boundingRect() const override;
    void paint(QPainter* painter, const QStyleOptionGraphicsItem* option,
               QWidget* widget) override;

private:
    double progress_ = 0;
    double radius_;
};