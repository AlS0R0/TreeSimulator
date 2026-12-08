#include "kraken_item.h"

#include "node_item.h"
#include "splash_item.h"

#include <QGraphicsScene>
#include <QPainter>
#include <QPainterPath>
#include <QVariantAnimation>

#include <algorithm>
#include <cmath>

namespace {

QPointF cubic_point(const QPointF& p0, const QPointF& p1,
                    const QPointF& p2, const QPointF& p3, double f) {
    double u = 1 - f;
    return u * u * u * p0 + 3 * u * u * f * p1 +
           3 * u * f * f * p2 + f * f * f * p3;
}

}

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
    return QRectF(-130, -110, 260, 350);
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

    double ring_alpha = 130 * (1.0 - sub) * std::clamp(t / 0.1, 0.0, 1.0);
    if (ring_alpha > 1) {
        painter->setBrush(Qt::NoBrush);
        painter->setPen(QPen(QColor(170, 215, 255, int(ring_alpha)), 1.6));
        painter->drawEllipse(QPointF(0, 82),
                             62 + 30 * std::clamp(t / 0.3, 0.0, 1.0), 10);
        painter->setPen(QPen(QColor(170, 215, 255, int(ring_alpha * 0.6)), 1.2));
        painter->drawEllipse(QPointF(0, 84), 40, 6.5);
    }

    double head_rise = std::clamp(t / 0.28, 0.0, 1.0);
    QPointF head_center(0, -28 + (1 - head_rise) * 115 + drop +
                        std::sin(t * 10) * 2 * head_rise);

    painter->save();
    painter->translate(head_center);

    for (int side = -1; side <= 1; side += 2) {
        QPainterPath fin;
        fin.moveTo(side * 28, -36);
        fin.cubicTo(side * 52, -54, side * 58, -28, side * 36, -12);
        fin.cubicTo(side * 30, -20, side * 28, -28, side * 28, -36);
        fin.closeSubpath();
        painter->setPen(QPen(QColor(58, 14, 108), 1.5));
        painter->setBrush(QColor(106, 27, 154));
        painter->drawPath(fin);
    }

    QPainterPath mantle;
    mantle.moveTo(-34, 12);
    mantle.cubicTo(-42, -30, -26, -58, 0, -58);
    mantle.cubicTo(26, -58, 42, -30, 34, 12);
    mantle.cubicTo(18, 24, -18, 24, -34, 12);
    mantle.closeSubpath();

    QRadialGradient grad(QPointF(-10, -32), 72);
    grad.setColorAt(0, QColor(176, 108, 218));
    grad.setColorAt(0.55, QColor(123, 31, 162));
    grad.setColorAt(1, QColor(84, 20, 138));
    painter->setPen(QPen(QColor(58, 14, 108), 2));
    painter->setBrush(grad);
    painter->drawPath(mantle);

    painter->setPen(Qt::NoPen);
    painter->setBrush(QColor(70, 16, 120, 90));
    painter->drawEllipse(QPointF(-18, -40), 4, 3.4);
    painter->drawEllipse(QPointF(14, -46), 3, 2.6);
    painter->drawEllipse(QPointF(25, -16), 3.5, 3);
    painter->drawEllipse(QPointF(-27, -8), 3, 2.6);
    painter->setBrush(QColor(255, 255, 255, 60));
    painter->drawEllipse(QPointF(-14, -42), 9, 5);

    for (int side = -1; side <= 1; side += 2) {
        QPointF eye(side * 14, -2);
        painter->setPen(QPen(QColor(40, 10, 60), 1.4));
        painter->setBrush(QColor(253, 216, 53));
        painter->drawEllipse(eye, 8, 7);
        painter->setPen(Qt::NoPen);
        painter->setBrush(QColor(25, 12, 35));
        painter->drawEllipse(eye + QPointF(0, 0.5), 2.2, 4.6);
        painter->setBrush(QColor(255, 255, 255, 210));
        painter->drawEllipse(eye + QPointF(-2.4, -2.4), 1.6, 1.4);

        QPainterPath brow;
        brow.moveTo(side * 5, -12);
        brow.quadTo(side * 14, -15, side * 23, -9);
        painter->setPen(QPen(QColor(40, 10, 60), 2.4, Qt::SolidLine, Qt::RoundCap));
        painter->setBrush(Qt::NoBrush);
        painter->drawPath(brow);
    }

    QPainterPath mouth;
    mouth.moveTo(-6, 15);
    mouth.quadTo(0, 19, 6, 15);
    painter->setPen(QPen(QColor(40, 10, 60), 1.8, Qt::SolidLine, Qt::RoundCap));
    painter->setBrush(Qt::NoBrush);
    painter->drawPath(mouth);

    painter->restore();

    for (int i = 0; i < 6; ++i) {
        double start = 0.2 + i * 0.045;
        double rise = std::clamp((t - start) / 0.24, 0.0, 1.0);
        if (rise <= 0) continue;

        double bx = (i - 2.5) * 24;
        double sway = std::sin(t * 14 + i * 1.9) * 9 * rise;
        double curl = (std::sin(t * 9 + i * 2.3) * 6 + (i < 3 ? -7 : 7)) * rise;
        double tip_y = 55 - rise * 105 + drop;
        double base_y = 72 + drop + (1 - rise) * 70;

        QPointF p0(bx, base_y);
        QPointF p1(bx + sway * 0.3, base_y - (base_y - tip_y) * 0.4);
        QPointF p2(bx + sway, tip_y + 26);
        QPointF p3(bx + sway + curl, tip_y);

        const int samples = 14;
        QVector<QPointF> pts;
        QVector<QPointF> left;
        QVector<QPointF> right;
        QVector<double> widths;
        for (int k = 0; k <= samples; ++k) {
            double f = double(k) / samples;
            QPointF p = cubic_point(p0, p1, p2, p3, f);
            QPointF a = cubic_point(p0, p1, p2, p3, std::max(0.0, f - 0.05));
            QPointF b = cubic_point(p0, p1, p2, p3, std::min(1.0, f + 0.05));
            QPointF tangent = b - a;
            double len = std::hypot(tangent.x(), tangent.y());
            if (len < 1e-6) len = 1e-6;
            QPointF normal(-tangent.y() / len, tangent.x() / len);
            double w = 8.5 * (1 - f) + 1.2;
            pts.append(p);
            widths.append(w);
            left.append(p + normal * w);
            right.append(p - normal * w);
        }

        QPainterPath body;
        body.moveTo(left[0]);
        for (int k = 1; k <= samples; ++k) body.lineTo(left[k]);
        for (int k = samples; k >= 0; --k) body.lineTo(right[k]);
        body.closeSubpath();

        QLinearGradient grad(p0, p3);
        grad.setColorAt(0, QColor(94, 24, 150));
        grad.setColorAt(1, QColor(163, 86, 208));
        painter->setPen(QPen(QColor(58, 14, 108), 1.2));
        painter->setBrush(grad);
        painter->drawPath(body);

        for (int k = 2; k <= samples - 2; k += 2) {
            QPointF a = pts[std::max(0, k - 1)];
            QPointF b = pts[std::min(samples, k + 1)];
            QPointF tangent = b - a;
            double len = std::hypot(tangent.x(), tangent.y());
            if (len < 1e-6) len = 1e-6;
            QPointF normal(-tangent.y() / len, tangent.x() / len);
            QPointF center = pts[k] - normal * widths[k] * 0.3;
            double r = widths[k] * 0.48;
            painter->setPen(QPen(QColor(146, 74, 158), 0.8));
            painter->setBrush(QColor(244, 190, 228));
            painter->drawEllipse(center, r, r);
            painter->setPen(Qt::NoPen);
            painter->setBrush(QColor(196, 116, 186));
            painter->drawEllipse(center, r * 0.45, r * 0.45);
        }
    }

}
