#pragma once

#include <QGraphicsObject>

#include "tree_layout.h"

class NodeItem : public QGraphicsObject {
    Q_OBJECT

public:
    NodeItem(const layoutNode& node, bool rb_mode, QGraphicsItem* parent = nullptr);

    QRectF boundingRect() const override;
    QPainterPath shape() const override;
    void paint(QPainter* painter, const QStyleOptionGraphicsItem* option,
               QWidget* widget) override;

    std::vector<int> keys() const;
    bool is_rect() const;
    void set_red(bool red);
    void set_highlight(bool on);

signals:
    void key_clicked(int key);

protected:
    void mousePressEvent(QGraphicsSceneMouseEvent* event) override;

private:
    int key_at(double local_x) const;

    std::vector<int> keys_;
    bool is_red_;
    bool is_rect_;
    bool rb_mode_;
    bool highlight_ = false;
    double width_;
};