#pragma once

#include <QGraphicsObject>
#include <QPointF>

class NodeItem;

class KrakenItem : public QGraphicsObject {
    Q_OBJECT

public:
    explicit KrakenItem(NodeItem* victim, QGraphicsItem* parent = nullptr);

    QRectF boundingRect() const override;
    void paint(QPainter* painter, const QStyleOptionGraphicsItem* option,
               QWidget* widget) override;

signals:
    void finished();

private:
    void apply_progress(double value);
    void spawn_splash();

    NodeItem* victim_;
    QPointF victim_pos_;
    double progress_ = 0;
    bool emerged_ = false;
    bool submerged_ = false;
};