#include "sea_view.h"

#include <QKeyEvent>
#include <QPainter>
#include <QWheelEvent>

#include <algorithm>

SeaView::SeaView(QGraphicsScene* scene, QWidget* parent)
    : QGraphicsView(scene, parent) {
    setRenderHint(QPainter::Antialiasing);
    setTransformationAnchor(QGraphicsView::AnchorUnderMouse);
    setResizeAnchor(QGraphicsView::AnchorViewCenter);
    setFrameShape(QFrame::NoFrame);
    setFocusPolicy(Qt::StrongFocus);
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

void SeaView::drawBackground(QPainter* painter, const QRectF&) {
    painter->save();
    painter->resetTransform();
    QRectF area = viewport()->rect();

    QLinearGradient sea(area.topLeft(), area.bottomLeft());
    sea.setColorAt(0, QColor(7, 22, 45));
    sea.setColorAt(0.6, QColor(9, 34, 66));
    sea.setColorAt(1, QColor(12, 45, 84));
    painter->fillRect(area, sea);

    painter->restore();
}
