#include "sea_view.h"

#include <QKeyEvent>
#include <QPainter>
#include <QPainterPath>
#include <QTimer>
#include <QWheelEvent>

#include <algorithm>
#include <cmath>

namespace {

constexpr double kPi = 3.14159265358979323846;
constexpr double kTick = 0.033;

QPainterPath hump_path(double w, double h) {
    QPainterPath path;
    path.moveTo(0, 0);
    path.cubicTo(w * 0.18, -h * 0.25, w * 0.28, -h, w * 0.38, -h);
    path.cubicTo(w * 0.52, -h * 0.9, w * 0.72, -h * 0.3, w, 0);
    path.closeSubpath();
    return path;
}

}

SeaView::SeaView(QGraphicsScene* scene, QWidget* parent)
    : QGraphicsView(scene, parent), rng_(std::random_device{}()) {
    setRenderHint(QPainter::Antialiasing);
    setTransformationAnchor(QGraphicsView::AnchorUnderMouse);
    setResizeAnchor(QGraphicsView::AnchorViewCenter);
    setFrameShape(QFrame::NoFrame);
    setFocusPolicy(Qt::StrongFocus);

    QTimer* timer = new QTimer(this);
    connect(timer, &QTimer::timeout, this, [this] {
        tick_waves();
    });
    timer->start(33);
}

void SeaView::set_tree_size(int count) {
    wave_target_ = std::clamp(1 + count / 6, 1, 10);
}

void SeaView::set_zoom(double value) {
    double z = std::clamp(value, 0.1, 12.0);
    QPointF center = mapToScene(viewport()->rect().center());
    resetTransform();
    scale(z, z);
    centerOn(center);
    emit zoom_changed(z);
}

void SeaView::wheelEvent(QWheelEvent* event) {
    double current = transform().m11();
    double factor = event->angleDelta().y() > 0 ? 1.09 : 1.0 / 1.09;
    double next = current * factor;
    if (next < 0.1 || next > 12.0) return;
    scale(factor, factor);
    emit zoom_changed(transform().m11());
}

void SeaView::keyPressEvent(QKeyEvent* event) {
    QPointF step;
    switch (event->key()) {
    case Qt::Key_Left: step = QPointF(-80, 0); break;
    case Qt::Key_Right: step = QPointF(80, 0); break;
    case Qt::Key_Up: step = QPointF(0, -80); break;
    case Qt::Key_Down: step = QPointF(0, 80); break;
    default:
        QGraphicsView::keyPressEvent(event);
        return;
    }
    centerOn(mapToScene(viewport()->rect().center() + step.toPoint()));
    event->accept();
}

void SeaView::tick_waves() {
    for (int i = waves_.size() - 1; i >= 0; --i) {
        waves_[i].age += kTick;
        if (waves_[i].age >= waves_[i].life) {
            waves_.removeAt(i);
        }
    }

    spawn_in_ -= kTick;
    if (spawn_in_ <= 0 && waves_.size() < wave_target_) {
        std::uniform_real_distribution<double> fx(0.08, 0.92);
        std::uniform_real_distribution<double> fy(0.15, 0.9);
        std::uniform_real_distribution<double> fs(0.7, 1.5);
        std::uniform_real_distribution<double> fl(2.6, 4.2);
        std::uniform_int_distribution<int> fsd(0, 1000000);

        WaveSpot spot;
        spot.pos = QPointF(fx(rng_) * viewport()->width(),
                           fy(rng_) * viewport()->height());
        spot.scale = fs(rng_);
        spot.age = 0;
        spot.life = fl(rng_);
        spot.seed = fsd(rng_);
        waves_.push_back(spot);

        std::uniform_real_distribution<double> fi(0.35, 0.9);
        spawn_in_ = fi(rng_);
    }
    viewport()->update();
}

void SeaView::paint_wave(QPainter* painter, const WaveSpot& spot) {
    double alpha = std::sin(kPi * spot.age / spot.life);
    painter->save();
    painter->translate(spot.pos);
    painter->scale(spot.scale, spot.scale);

    const double offsets[][3] = {
        {-60, 12, 0.8}, {55, 8, 0.9}, {0, 0, 1.0}
    };
    for (int k = 0; k < 3; ++k) {
        double w = 95 * offsets[k][2];
        double h = 24 * offsets[k][2];
        painter->save();
        painter->translate(offsets[k][0], offsets[k][1]);

        painter->setPen(Qt::NoPen);
        painter->setBrush(QColor(16, 58, 102, int(200 * alpha)));
        painter->drawPath(hump_path(w, h));

        QPainterPath face;
        face.moveTo(w * 0.05, -h * 0.1);
        face.cubicTo(w * 0.18, -h * 0.3, w * 0.27, -h * 0.9, w * 0.37, -h * 0.95);
        face.cubicTo(w * 0.3, -h * 0.6, w * 0.2, -h * 0.25, w * 0.12, -h * 0.05);
        face.closeSubpath();
        painter->setBrush(QColor(120, 180, 230, int(80 * alpha)));
        painter->drawPath(face);

        QPainterPath crest;
        crest.moveTo(w * 0.2, -h * 0.62);
        crest.cubicTo(w * 0.27, -h * 0.95, w * 0.31, -h * 1.02, w * 0.38, -h * 1.0);
        crest.cubicTo(w * 0.46, -h * 0.97, w * 0.52, -h * 0.85, w * 0.58, -h * 0.7);
        painter->setPen(QPen(QColor(255, 255, 255, int(230 * alpha)), 2.4,
                             Qt::SolidLine, Qt::RoundCap));
        painter->setBrush(Qt::NoBrush);
        painter->drawPath(crest);

        painter->setPen(Qt::NoPen);
        painter->setBrush(QColor(255, 255, 255, int(200 * alpha)));
        for (int d = 0; d < 4; ++d) {
            double f = ((spot.seed + k * 37 + d * 61) % 100) / 100.0;
            double dx = w * (0.22 + 0.34 * f);
            double dy = -h * (0.8 + 0.25 * ((spot.seed + d * 13) % 7) / 7.0);
            double r = 1.2 + 1.3 * ((spot.seed + d * 29) % 5) / 5.0;
            painter->drawEllipse(QPointF(dx, dy), r, r);
        }
        painter->restore();
    }
    painter->restore();
}

void SeaView::drawBackground(QPainter* painter, const QRectF&) {
    painter->save();
    painter->resetTransform();
    QRectF area = viewport()->rect();

    QLinearGradient sea(area.topLeft(), area.bottomLeft());
    sea.setColorAt(0, QColor(7, 22, 45));
    sea.setColorAt(0.6, QColor(9, 34, 66));
    sea.setColorAt(1, QColor(12, 45, 84));
    painter->fillRect(area, sea);

    painter->setRenderHint(QPainter::Antialiasing);
    for (const WaveSpot& spot : waves_) {
        paint_wave(painter, spot);
    }
    painter->restore();
}