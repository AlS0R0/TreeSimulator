#pragma once

#include <QQuickWidget>

class SeaBridge;

class SeaView : public QQuickWidget {
    Q_OBJECT

public:
    explicit SeaView(QWidget* parent = nullptr);

    SeaBridge* bridge() const;
    double zoom() const;
    void set_zoom(double value);
    void fit(const QRectF& bounds);
    void reset_view();

signals:
    void zoom_changed(double value);

private:
    void apply_view(double zoom, double cx, double cy);

    SeaBridge* bridge_ = nullptr;
};
