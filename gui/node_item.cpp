#include "node_item.h"

#include <QGraphicsSceneMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QStyleOptionGraphicsItem>

#include <algorithm>

namespace {

QColor contrast_color(const QColor& fill) {
    return fill.lightness() > 140 ? QColor(0, 0, 0) : QColor(255, 255, 255);
}

QFont fit_font(const QString& text, double max_width) {
    QFont font;
    int size = 13;
    font.setPixelSize(size);
    QFontMetrics metrics(font);
    while (size > 6 && metrics.horizontalAdvance(text) > max_width) {
        --size;
        font.setPixelSize(size);
        metrics = QFontMetrics(font);
    }
    return font;
}

}

NodeItem::NodeItem(const layoutNode& node, bool rb_mode, QGraphicsItem* parent)
    : QGraphicsObject(parent),
      keys_(node.keys),
      is_red_(node.is_red),
      is_rect_(node.is_rect),
      rb_mode_(rb_mode),
      width_(node.width) {
    setZValue(10);
    setCursor(Qt::PointingHandCursor);
    setAcceptHoverEvents(true);
}

std::vector<int> NodeItem::keys() const {
    return keys_;
}

bool NodeItem::is_rect() const {
    return is_rect_;
}

void NodeItem::set_red(bool red) {
    if (is_red_ == red) return;
    is_red_ = red;
    update();
}

void NodeItem::set_highlight(bool on) {
    if (highlight_ == on) return;
    highlight_ = on;
    update();
}

QRectF NodeItem::boundingRect() const {
    if (is_rect_) {
        return QRectF(-width_ / 2 - 6, -kRectHeight / 2 - 6,
                      width_ + 12, kRectHeight + 12);
    }
    return QRectF(-kNodeRadius - 6, -kNodeRadius - 6,
                  kNodeRadius * 2 + 12, kNodeRadius * 2 + 12);
}

QPainterPath NodeItem::shape() const {
    QPainterPath path;
    if (is_rect_) {
        path.addRoundedRect(QRectF(-width_ / 2, -kRectHeight / 2,
                                   width_, kRectHeight), 8, 8);
    } else {
        path.addEllipse(QPointF(0, 0), kNodeRadius, kNodeRadius);
    }
    return path;
}

void NodeItem::paint(QPainter* painter, const QStyleOptionGraphicsItem* option,
                     QWidget*) {
    painter->setRenderHint(QPainter::Antialiasing);

    QColor fill;
    if (rb_mode_) {
        fill = is_red_ ? QColor(198, 40, 40) : QColor(28, 28, 32);
    } else {
        fill = is_rect_ ? QColor(21, 101, 192) : QColor(30, 136, 229);
    }
    if (option->state & QStyle::State_MouseOver) {
        fill = fill.lighter(120);
    }

    if (is_rect_) {
        QRectF rect(-width_ / 2, -kRectHeight / 2, width_, kRectHeight);
        QLinearGradient grad(rect.topLeft(), rect.bottomLeft());
        grad.setColorAt(0, fill.lighter(115));
        grad.setColorAt(1, fill);
        painter->setPen(QPen(fill.darker(160), 2));
        painter->setBrush(grad);
        painter->drawRoundedRect(rect, 8, 8);

        double cell = width_ / keys_.size();
        painter->setPen(QPen(fill.darker(140), 1));
        for (size_t i = 1; i < keys_.size(); ++i) {
            double x = -width_ / 2 + cell * i;
            painter->drawLine(QPointF(x, rect.top() + 4),
                              QPointF(x, rect.bottom() - 4));
        }

        painter->setPen(contrast_color(fill));
        for (size_t i = 0; i < keys_.size(); ++i) {
            QString text = QString::number(keys_[i]);
            painter->setFont(fit_font(text, cell - 8));
            QRectF cell_rect(-width_ / 2 + cell * i, rect.top(),
                             cell, kRectHeight);
            painter->drawText(cell_rect, Qt::AlignCenter, text);
        }
    } else {
        QRectF rect(-kNodeRadius, -kNodeRadius,
                    kNodeRadius * 2, kNodeRadius * 2);
        QRadialGradient grad(QPointF(-kNodeRadius * 0.35, -kNodeRadius * 0.4),
                             kNodeRadius * 1.6);
        grad.setColorAt(0, fill.lighter(130));
        grad.setColorAt(1, fill);
        painter->setPen(QPen(fill.darker(160), 2));
        painter->setBrush(grad);
        painter->drawEllipse(rect);

        QString text = QString::number(keys_[0]);
        painter->setFont(fit_font(text, kNodeRadius * 2 - 10));
        painter->setPen(contrast_color(fill));
        painter->drawText(rect, Qt::AlignCenter, text);
    }

    if (highlight_) {
        painter->setPen(QPen(QColor(255, 213, 79), 3));
        painter->setBrush(Qt::NoBrush);
        if (is_rect_) {
            painter->drawRoundedRect(QRectF(-width_ / 2 - 4, -kRectHeight / 2 - 4,
                                            width_ + 8, kRectHeight + 8), 10, 10);
        } else {
            painter->drawEllipse(QPointF(0, 0), kNodeRadius + 4, kNodeRadius + 4);
        }
    }
}

void NodeItem::mousePressEvent(QGraphicsSceneMouseEvent* event) {
    if (event->button() == Qt::LeftButton) {
        emit key_clicked(key_at(event->pos().x()));
        event->accept();
        return;
    }
    QGraphicsObject::mousePressEvent(event);
}

int NodeItem::key_at(double local_x) const {
    if (!is_rect_ || keys_.size() == 1) return keys_[0];
    double cell = width_ / keys_.size();
    int index = static_cast<int>((local_x + width_ / 2) / cell);
    index = std::clamp(index, 0, static_cast<int>(keys_.size()) - 1);
    return keys_[index];
}