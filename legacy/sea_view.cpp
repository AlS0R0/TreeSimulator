#include "sea_view.h"

#include "sea_bridge.h"

#include <QQmlContext>
#include <QQuickItem>

#include <algorithm>
#include <cmath>

SeaView::SeaView(QWidget* parent) : QQuickWidget(parent) {
    bridge_ = new SeaBridge(this);
    rootContext()->setContextProperty("bridge", bridge_);
    setResizeMode(SizeRootObjectToView);
    setSource(QUrl(QStringLiteral("qrc:/qml/SeaView.qml")));
    setFocusPolicy(Qt::StrongFocus);

    QQuickItem* root = rootObject();
    connect(root, SIGNAL(view_zoom_changed(double)),
            this, SIGNAL(zoom_changed(double)));
}

SeaBridge* SeaView::bridge() const {
    return bridge_;
}

double SeaView::zoom() const {
    return rootObject()->property("zoom").toDouble();
}

void SeaView::set_zoom(double value) {
    double z = std::clamp(value, 0.1, 12.0);
    QQuickItem* root = rootObject();
    double cx = root->property("cx").toDouble();
    double cy = root->property("cy").toDouble();
    apply_view(z, cx, cy);
}

void SeaView::fit(const QRectF& bounds) {
    if (bounds.isNull()) {
        reset_view();
        return;
    }
    double vw = width();
    double vh = height();
    double z = std::min(vw / bounds.width(), vh / bounds.height());
    if (z > 1.4) z = 1.0;
    z = std::clamp(z, 0.1, 12.0);
    apply_view(z, bounds.center().x(), bounds.center().y());
}

void SeaView::reset_view() {
    apply_view(1.0, 0.0, 0.0);
}

void SeaView::apply_view(double zoom, double cx, double cy) {
    QQuickItem* root = rootObject();
    root->setProperty("cx", cx);
    root->setProperty("cy", cy);
    root->setProperty("zoom", zoom);
    emit zoom_changed(zoom);
}
