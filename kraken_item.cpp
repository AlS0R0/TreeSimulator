#include "kraken_item.h"

#include "node_item.h"
#include "splash_item.h"

#include <QGraphicsScene>
#include <QPainter>
#include <QPainterPath>
#include <QVariantAnimation>

#include <algorithm>
#include <cmath>

KrakenItem::KrakenItem(NodeItem* victim, QGraphicsItem* parent)
    : QGraphicsObject(parent), victim_(victim), victim_pos_(victim->pos()) {
    setZValue(9);

    QVariantAnimation* anim = new QVariantAnimation(this);
    anim->setDuration(2600);
    anim->setStartValue(0.0);
    anim->setEndValue(1.0);
    connect(anim, &QVariantAnimation::valueChanged, this,
            [this](const QVariant& value) {
        apply_progress(value.toDouble());
    });
    connect(anim, &QVariantAnimation::finished, this, [this] {
        emit finished();
        deleteLater();
    });
    anim->start();
}

QRectF KrakenItem::boundingRect() const {
    return QRectF(-100, -80, 200, 300);
}

void KrakenItem::spawn_splash() {
    if (!scene()) return;
    SplashItem* splash = new SplashItem(34);
    splash->setPos(mapToScene(QPointF(0, 20)));
    scene()->addItem(splash);
}

void KrakenItem::apply_progress(double value) {
    progress_ = value;

    if (!emerged_ && value > 0.02) {
        emerged_ = true;
        spawn_splash();
    }
    if (!submerged_ && value >= 0.8) {
        submerged_ = true;
        spawn_splash();
    }

    if (victim_) {
        double sub = std::clamp((value - 0.8) / 0.2, 0.0, 1.0);
        victim_->setPos(victim_pos_ + QPointF(0, sub * 95));
        victim_->setOpacity(1.0 - sub);
    }
    update();
}

void KrakenItem::paint(QPainter* painter, const QStyleOptionGraphicsItem*,
                       QWidget*) {
    painter->setRenderHint(QPainter::Antialiasing);
    double t = progress_;
    double sub = std::clamp((t - 0.8) / 0.2, 0.0, 1.0);
    double drop = sub * 130;
    painter->setOpacity(1.0 - sub);

    for (int i = 0; i < 5; ++i) {
        double start = 0.22 + i * 0.05;
        double rise = std::clamp((t - start) / 0.22, 0.0, 1.0);
        if (rise <= 0) continue;

        double bx = (i - 2) * 26.0;
        double sway = std::sin(t * 16 + i * 1.7) * 7 * rise;
        double tip_y = 60 - rise * 95 + drop;
        double base_y = 70 + drop + (1 - rise) * 60;

        QPainterPath path;
        path.moveTo(bx - 7, base_y);
        path.cubicTo(bx - 9 + sway * 0.4, (base_y + tip_y) / 2,
                     bx - 4 + sway, tip_y + 18,
                     bx + sway, tip_y);
        path.cubicTo(bx + 4 + sway, tip_y + 18,
                     bx + 9 + sway * 0.4, (base_y + tip_y) / 2,
                     bx + 7, base_y);
        path.closeSubpath();

        painter->setPen(QPen(QColor(74, 20, 140), 1.5));
        painter->setBrush(QColor(123, 31, 162));
        painter->drawPath(path);

        painter->setPen(Qt::NoPen);
        painter->setBrush(QColor(206, 147, 216, 200));
        for (int s = 1; s <= 3; ++s) {
            double f = s / 4.0;
            double sx = bx + sway * f;
            double sy = base_y + (tip_y - base_y) * f;
            painter->drawEllipse(QPointF(sx, sy), 2.2, 2.2);
        }
    }

    double head_rise = std::clamp(t / 0.28, 0.0, 1.0);
    QPointF head_center(0, -30 + (1 - head_rise) * 110 + drop);

    QRadialGradient grad(head_center + QPointF(-8, -10), 60);
    grad.setColorAt(0, QColor(156, 77, 204));
    grad.setColorAt(1, QColor(106, 27, 154));
    painter->setPen(QPen(QColor(74, 20, 140), 2));
    painter->setBrush(grad);
    painter->drawEllipse(head_center, 34, 30);

    for (int side = -1; side <= 1; side += 2) {
        QPointF eye = head_center + QPointF(side * 13, 2);
        painter->setPen(QPen(QColor(40, 10, 60), 1));
        painter->setBrush(QColor(253, 216, 53));
        painter->drawEllipse(eye, 7.5, 6.5);
        painter->setPen(Qt::NoPen);
        painter->setBrush(QColor(20, 10, 30));
        painter->drawEllipse(eye + QPointF(0, 1), 2.6, 3.4);
    }
}