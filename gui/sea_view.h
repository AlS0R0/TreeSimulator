#pragma once

#include <QGraphicsView>
#include <QPointF>
#include <QVector>

#include <random>

class QKeyEvent;

class SeaView : public QGraphicsView {
    Q_OBJECT

public:
    explicit SeaView(QGraphicsScene* scene, QWidget* parent = nullptr);

    void set_tree_size(int count);
    void set_zoom(double value);

signals:
    void zoom_changed(double value);

protected:
    void drawBackground(QPainter* painter, const QRectF& rect) override;
    void wheelEvent(QWheelEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;

private:
    struct WaveSpot {
        QPointF pos;
        double scale;
        double age;
        double life;
        int seed;
    };

    void tick_waves();
    void paint_wave(QPainter* painter, const WaveSpot& spot);

    QVector<WaveSpot> waves_;
    int wave_target_ = 1;
    double spawn_in_ = 0.5;
    std::mt19937 rng_;
};