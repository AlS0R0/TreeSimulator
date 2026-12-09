#pragma once

#include <QGraphicsView>

class QKeyEvent;

class SeaView : public QGraphicsView {
    Q_OBJECT

public:
    explicit SeaView(QGraphicsScene* scene, QWidget* parent = nullptr);

    void set_zoom(double value);

signals:
    void zoom_changed(double value);

protected:
    void drawBackground(QPainter* painter, const QRectF& rect) override;
    void wheelEvent(QWheelEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;
};
