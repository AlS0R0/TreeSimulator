#include "splash_item.h"

#include <QPainter>
#include <QVariantAnimation>

#include <cmath>

namespace {
constexpr double kPi = 3.14159265358979323846;
}

SplashItem::SplashItem(double radius, QGraphicsItem* parent)
    : QGraphicsObject(parent), radius_(radius) {
    setZValue(30);

    QVariantAnimation* anim = new QVariantAnimation(this);
    anim->setDuration(700);
    anim->setStartValue(0.0);
    anim->setEndValue(1.0);
    connect(anim, &QVariantAnimation::valueChanged, this,
            [this](const QVariant& value) {
        progress_ = value.toDouble();
        update();
    });
    connect(anim, &QVariantAnimation::finished, this, &QObject::deleteLater);
    anim->start();
}

QRectF SplashItem::boundingRect() const {
    double r = radius_ * 2.4;
    return QRectF(-r, -r, r * 2, r * 2);
}

void SplashItem::paint(QPainter* painter, const QStyleOptionGraphicsItem*,
                       QWidget*) {
    painter->setRenderHint(QPainter::Antialiasing);
    double t = progress_;

    double ring_r = radius_ * (0.4 + 1.4 * t);
    painter->setPen(QPen(QColor(255, 255, 255, int(160 * (1 - t))), 2.5));
    painter->setBrush(Qt::NoBrush);
    painter->drawEllipse(QPointF(0, radius_ * 0.35), ring_r, ring_r * 0.32);

    painter->setPen(Qt::NoPen);
    for (int i = 0; i < 8; ++i) {
        double angle = (i / 8.0) * 2 * kPi + 0.4;
        double speed = radius_ * (1.1 + 0.5 * std::sin(i * 2.7));
        double dx = std::cos(angle) * speed * t;
        double dy = -std::abs(std::sin(angle)) * speed * 1.2 * t
                    + radius_ * 1.6 * t * t;
        painter->setBrush(QColor(235, 248, 255, int(220 * (1 - t))));
        double drop = 2.6 * (1 - t) + 0.6;
        painter->drawEllipse(QPointF(dx, dy), drop, drop);
    }
}