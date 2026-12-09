#include "kraken_item.h"

#include "node_item.h"
#include "splash_item.h"

#include <QGraphicsScene>
#include <QPainter>
#include <QPixmap>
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
    static const QPixmap head(QStringLiteral(":/assets/kraken_head.png"));
    static const QPixmap tentacles(QStringLiteral(":/assets/kraken_tentacles.png"));

    painter->setRenderHint(QPainter::Antialiasing);
    painter->setRenderHint(QPainter::SmoothPixmapTransform);
    double t = progress_;
    double sub = std::clamp((t - 0.8) / 0.2, 0.0, 1.0);
    double drop = sub * 130;
    painter->setOpacity(1.0 - sub);

    double head_rise = std::clamp(t / 0.28, 0.0, 1.0);
    QPointF head_center(0, -28 + (1 - head_rise) * 115 + drop +
                        std::sin(t * 10) * 2 * head_rise);
    double hw = 96;
    double hh = hw * head.height() / head.width();
    painter->drawPixmap(QRectF(head_center.x() - hw / 2,
                               head_center.y() - hh / 2, hw, hh),
                        head, head.rect());

    double rise = std::clamp((t - 0.2) / 0.24, 0.0, 1.0);
    if (rise <= 0) return;

    double tw = 190;
    double th = tw * tentacles.height() / tentacles.width();
    painter->save();
    painter->translate(0, 74 + drop);
    painter->rotate(std::sin(t * 9) * 2.5 * rise);
    painter->translate(std::sin(t * 14) * 3 * rise, -th + (1 - rise) * 120);
    painter->drawPixmap(QRectF(-tw / 2, 0, tw, th), tentacles, tentacles.rect());
    painter->restore();
}
