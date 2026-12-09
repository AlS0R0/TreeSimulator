#include "mainwindow.h"
#include "./ui_mainwindow.h"

#include "kraken_item.h"
#include "edge_item.h"
#include "node_item.h"
#include "sea_view.h"
#include "splash_item.h"
#include "tree_layout.h"
#include "treeSnapshot.h"

#include <QFont>
#include <QFrame>
#include <QGraphicsScene>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPainter>
#include <QPointer>
#include <QPropertyAnimation>
#include <QPushButton>
#include <QSlider>
#include <QSpinBox>
#include <QTimer>
#include <QToolButton>
#include <QVBoxLayout>

#include <algorithm>
#include <cmath>
#include <map>

namespace {

constexpr int kGlideMs = 550;
constexpr int kValueLimit = 1000000;

QFrame* plaque_frame() {
    QFrame* frame = new QFrame();
    frame->setObjectName("plaque");
    return frame;
}

QLabel* plaque_title(const QString& text) {
    QLabel* label = new QLabel(text);
    label->setObjectName("plaque_title");
    return label;
}

QSpinBox* value_spin(int value) {
    QSpinBox* spin = new QSpinBox();
    spin->setRange(-kValueLimit, kValueLimit);
    spin->setValue(value);
    return spin;
}

QString key_signature(const std::vector<int>& keys) {
    QString signature;
    for (int key : keys) {
        signature += QString::number(key) + ',';
    }
    return signature;
}

class FlyKeyItem : public QGraphicsObject {
public:
    explicit FlyKeyItem(const QString& text) : text_(text) {
        font_.setPixelSize(13);
        font_.setBold(true);
        QFontMetricsF metrics(font_);
        QSizeF size = metrics.size(Qt::TextSingleLine, text_);
        rect_ = QRectF(-size.width() / 2, -size.height() / 2,
                       size.width(), size.height());
    }

    QRectF boundingRect() const override {
        return rect_;
    }

    void paint(QPainter* painter, const QStyleOptionGraphicsItem*, QWidget*) override {
        painter->setRenderHint(QPainter::TextAntialiasing);
        painter->setFont(font_);
        painter->setPen(QColor(255, 213, 79));
        painter->drawText(rect_, Qt::AlignCenter, text_);
    }

private:
    QString text_;
    QFont font_;
    QRectF rect_;
};

}

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    setWindowTitle("TreeSimulator");
    resize(1200, 760);
    setStyleSheet(
        "QFrame#plaque { background: rgba(8, 26, 52, 215);"
        " border: 1px solid rgba(140, 190, 255, 90); border-radius: 14px; }"
        "QLabel { color: #dceeff; }"
        "QLabel#plaque_title { color: #8fc7ff; font-size: 11px; }"
        "QLabel#tree_name { color: #ffffff; font-size: 16px; font-weight: bold; }"
        "QSpinBox { background: rgba(255, 255, 255, 28); color: #ffffff;"
        " border: 1px solid rgba(140, 190, 255, 90); border-radius: 8px;"
        " padding: 3px 6px; min-width: 78px; }"
        "QPushButton { background: #1e88e5; color: white; border: none;"
        " border-radius: 10px; padding: 6px 14px; font-weight: bold; }"
        "QPushButton:hover { background: #42a5f5; }"
        "QPushButton:pressed { background: #1565c0; }"
        "QToolButton { color: #bfe3ff; background: transparent; border: none;"
        " font-size: 18px; padding: 4px 8px; }"
        "QToolButton:hover { color: #ffffff; }"
        "QScrollBar:vertical { background: rgba(8, 26, 52, 120); width: 8px; }"
        "QScrollBar::handle:vertical { background: rgba(140, 190, 255, 120);"
        " border-radius: 4px; min-height: 24px; }"
        "QScrollBar:horizontal { background: rgba(8, 26, 52, 120); height: 8px; }"
        "QScrollBar::handle:horizontal { background: rgba(140, 190, 255, 120);"
        " border-radius: 4px; min-width: 24px; }"
        "QScrollBar::add-line, QScrollBar::sub-line { width: 0; height: 0; }"
        "QSlider::groove:vertical { background: rgba(8, 26, 52, 160);"
        " width: 6px; border-radius: 3px; }"
        "QSlider::handle:vertical { background: #42a5f5; height: 26px;"
        " margin: 0 -6px; border-radius: 6px; }"
    );
    build_ui();
    rebuild_scene();
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::build_ui() {
    QWidget* central = ui->centralwidget;
    scene_ = new QGraphicsScene(this);
    view_ = new SeaView(scene_, central);

    QGridLayout* grid = new QGridLayout(central);
    grid->setContentsMargins(0, 0, 6, 0);
    grid->addWidget(view_, 0, 0);

    zoom_slider_ = new QSlider(Qt::Vertical, central);
    zoom_slider_->setRange(0, 100);
    zoom_slider_->setValue(48);
    zoom_slider_->setFixedWidth(18);
    grid->addWidget(zoom_slider_, 0, 1);
    connect(zoom_slider_, &QSlider::valueChanged, this, [this](int v) {
        view_->set_zoom(0.1 * std::pow(120.0, v / 100.0));
    });
    connect(view_, &SeaView::zoom_changed, this, [this](double) {
        sync_zoom_slider();
    });

    QWidget* panel = new QWidget(central);
    panel->setAttribute(Qt::WA_TranslucentBackground);
    QVBoxLayout* panel_layout = new QVBoxLayout(panel);
    panel_layout->setContentsMargins(0, 0, 0, 0);
    panel_layout->setSpacing(10);

    QFrame* switcher = plaque_frame();
    QHBoxLayout* switch_layout = new QHBoxLayout(switcher);
    switch_layout->setContentsMargins(10, 8, 10, 8);
    QToolButton* arrow_left = new QToolButton();
    arrow_left->setText("◀");
    QToolButton* arrow_right = new QToolButton();
    arrow_right->setText("▶");
    tree_name_ = new QLabel(TreeManager::name(current_));
    tree_name_->setObjectName("tree_name");
    tree_name_->setAlignment(Qt::AlignCenter);
    tree_name_->setMinimumWidth(230);
    switch_layout->addWidget(arrow_left);
    switch_layout->addWidget(tree_name_, 1);
    switch_layout->addWidget(arrow_right);
    panel_layout->addWidget(switcher, 0, Qt::AlignLeft);

    QHBoxLayout* controls = new QHBoxLayout();
    controls->setSpacing(10);

    QFrame* range = plaque_frame();
    QVBoxLayout* range_layout = new QVBoxLayout(range);
    range_layout->setContentsMargins(12, 8, 12, 10);
    range_layout->addWidget(plaque_title("Диапазон значений"));
    QHBoxLayout* range_row = new QHBoxLayout();
    range_lo_ = value_spin(-100);
    range_hi_ = value_spin(100);
    range_row->addWidget(range_lo_);
    range_row->addWidget(new QLabel("—"));
    range_row->addWidget(range_hi_);
    range_layout->addLayout(range_row);
    controls->addWidget(range);

    QFrame* random = plaque_frame();
    QVBoxLayout* random_layout = new QVBoxLayout(random);
    random_layout->setContentsMargins(12, 8, 12, 10);
    random_layout->addWidget(plaque_title("Случайная вставка"));
    QHBoxLayout* random_row = new QHBoxLayout();
    random_count_ = new QSpinBox();
    random_count_->setRange(1, 1000);
    random_count_->setValue(10);
    QPushButton* random_btn = new QPushButton("Вставить");
    random_row->addWidget(random_count_);
    random_row->addWidget(random_btn);
    random_layout->addLayout(random_row);
    controls->addWidget(random);

    QFrame* insert = plaque_frame();
    QVBoxLayout* insert_layout = new QVBoxLayout(insert);
    insert_layout->setContentsMargins(12, 8, 12, 10);
    insert_layout->addWidget(plaque_title("Вставка"));
    QHBoxLayout* insert_row = new QHBoxLayout();
    insert_value_ = value_spin(0);
    QPushButton* insert_btn = new QPushButton("Вставить");
    insert_row->addWidget(insert_value_);
    insert_row->addWidget(insert_btn);
    insert_layout->addLayout(insert_row);
    controls->addWidget(insert);

    QFrame* erase = plaque_frame();
    QVBoxLayout* erase_layout = new QVBoxLayout(erase);
    erase_layout->setContentsMargins(12, 8, 12, 10);
    erase_layout->addWidget(plaque_title("Удаление"));
    QHBoxLayout* erase_row = new QHBoxLayout();
    erase_value_ = value_spin(0);
    QPushButton* erase_btn = new QPushButton("Удалить");
    erase_row->addWidget(erase_value_);
    erase_row->addWidget(erase_btn);
    erase_layout->addLayout(erase_row);
    controls->addWidget(erase);

    panel_layout->addLayout(controls);
    panel->adjustSize();
    panel->move(16, 16);
    panel->raise();

    connect(arrow_left, &QToolButton::clicked, this, [this] {
        switch_tree(-1);
    });
    connect(arrow_right, &QToolButton::clicked, this, [this] {
        switch_tree(1);
    });
    connect(random_btn, &QPushButton::clicked, this, [this] {
        request_random();
    });
    connect(insert_btn, &QPushButton::clicked, this, [this] {
        request_insert(insert_value_->value());
    });
    connect(erase_btn, &QPushButton::clicked, this, [this] {
        request_erase(erase_value_->value());
    });
    connect(insert_value_->findChild<QLineEdit*>(), &QLineEdit::returnPressed,
            insert_btn, &QPushButton::click);
    connect(erase_value_->findChild<QLineEdit*>(), &QLineEdit::returnPressed,
            erase_btn, &QPushButton::click);
    connect(random_count_->findChild<QLineEdit*>(), &QLineEdit::returnPressed,
            random_btn, &QPushButton::click);
}

void MainWindow::rebuild_scene() {
    ++rebuild_id_;
    scene_->clear();
    nodes_.clear();
    edges_.clear();

    snapshotNode* snap = manager_.snapshot(current_);
    treeLayout layout = build_layout(snap);
    delete snap;

    bool rb_mode = current_ == TreeKind::kRedBlack;
    for (const layoutNode& node : layout.nodes) {
        NodeItem* item = new NodeItem(node, rb_mode);
        item->setPos(node.x, node.y);
        scene_->addItem(item);
        nodes_.push_back(item);
        connect(item, &NodeItem::key_clicked, this, [this](int key) {
            request_erase(key);
        });
    }
    make_edges(layout);
    fit_view();
}

void MainWindow::animate_insert() {
    snapshotNode* snap = manager_.snapshot(current_);
    treeLayout layout = build_layout(snap);
    delete snap;

    int id = ++rebuild_id_;
    bool rb_mode = current_ == TreeKind::kRedBlack;

    for (EdgeItem* edge : edges_) {
        QPropertyAnimation* fade = new QPropertyAnimation(edge, "opacity", edge);
        fade->setDuration(180);
        fade->setStartValue(edge->opacity());
        fade->setEndValue(0.0);
        connect(fade, &QPropertyAnimation::finished, edge, &QObject::deleteLater);
        fade->start();
    }
    edges_.clear();

    std::map<QString, QVector<NodeItem*>> old_by_key;
    for (NodeItem* item : nodes_) {
        old_by_key[key_signature(item->keys())].push_back(item);
    }

    QVector<NodeItem*> new_nodes;
    for (const layoutNode& node : layout.nodes) {
        QString signature = key_signature(node.keys);
        NodeItem* item = nullptr;
        auto it = old_by_key.find(signature);
        if (it != old_by_key.end() && !it->second.isEmpty()) {
            item = it->second.takeFirst();
            item->set_red(node.is_red);
        } else {
            item = new NodeItem(node, rb_mode);
            item->setPos(node.x, node.y + 70);
            item->setOpacity(0);
            scene_->addItem(item);
            connect(item, &NodeItem::key_clicked, this, [this](int key) {
                request_erase(key);
            });

            QPropertyAnimation* fade = new QPropertyAnimation(item, "opacity", item);
            fade->setDuration(kGlideMs);
            fade->setStartValue(0.0);
            fade->setEndValue(1.0);
            fade->start();

            SplashItem* splash = new SplashItem(30);
            splash->setPos(node.x, node.y);
            scene_->addItem(splash);
        }

        QPropertyAnimation* move = new QPropertyAnimation(item, "pos", item);
        move->setDuration(kGlideMs);
        move->setStartValue(item->pos());
        move->setEndValue(QPointF(node.x, node.y));
        move->setEasingCurve(QEasingCurve::OutCubic);
        move->start();

        new_nodes.push_back(item);
    }

    for (auto& entry : old_by_key) {
        for (NodeItem* item : entry.second) {
            QPropertyAnimation* fade = new QPropertyAnimation(item, "opacity", item);
            fade->setDuration(250);
            fade->setStartValue(item->opacity());
            fade->setEndValue(0.0);
            connect(fade, &QPropertyAnimation::finished, item, &QObject::deleteLater);
            fade->start();
        }
    }

    nodes_ = new_nodes;

    QTimer::singleShot(kGlideMs + 30, this, [this, layout, id] {
        if (id != rebuild_id_) return;
        make_edges(layout);
        for (EdgeItem* edge : edges_) {
            edge->setOpacity(0);
            QPropertyAnimation* fade = new QPropertyAnimation(edge, "opacity", edge);
            fade->setDuration(220);
            fade->setStartValue(0.0);
            fade->setEndValue(1.0);
            fade->start();
        }
        fit_view();
        finish_operation();
    });
}

void MainWindow::make_edges(const treeLayout& layout) {
    for (size_t i = 0; i < layout.nodes.size(); ++i) {
        const layoutNode& parent = layout.nodes[i];
        double parent_bottom = parent.y
                               + (parent.is_rect ? kRectHeight / 2 : kNodeRadius);
        for (size_t j = 0; j < parent.children.size(); ++j) {
            const layoutNode& child = layout.nodes[parent.children[j]];
            double child_top = child.y
                               - (child.is_rect ? kRectHeight / 2 : kNodeRadius);
            EdgeItem* edge = new EdgeItem(
                QPointF(parent.anchors[j], parent_bottom),
                QPointF(child.x, child_top));
            scene_->addItem(edge);
            edges_.push_back(edge);
        }
    }
}

void MainWindow::fit_view() {
    if (nodes_.isEmpty()) {
        view_->resetTransform();
        scene_->setSceneRect(-200, -150, 400, 300);
        view_->centerOn(0, 0);
        sync_zoom_slider();
        return;
    }

    QRectF bounds;
    for (NodeItem* item : nodes_) {
        bounds |= item->sceneBoundingRect();
    }
    scene_->setSceneRect(bounds.adjusted(-80, -80, 80, 80));
    view_->fitInView(scene_->sceneRect(), Qt::KeepAspectRatio);
    if (view_->transform().m11() > 1.4) {
        view_->resetTransform();
        view_->centerOn(bounds.center());
    }
    sync_zoom_slider();
}

void MainWindow::sync_zoom_slider() {
    double z = view_->transform().m11();
    int v = int(100 * std::log(z / 0.1) / std::log(120.0));
    zoom_slider_->blockSignals(true);
    zoom_slider_->setValue(std::clamp(v, 0, 100));
    zoom_slider_->blockSignals(false);
}

void MainWindow::enqueue(std::function<void()> op) {
    pending_.enqueue(std::move(op));
    if (!busy_) process_next();
}

void MainWindow::process_next() {
    if (pending_.isEmpty()) {
        busy_ = false;
        return;
    }
    busy_ = true;
    std::function<void()> op = pending_.dequeue();
    op();
}

void MainWindow::finish_operation() {
    process_next();
}

void MainWindow::switch_tree(int direction) {
    pending_.clear();
    busy_ = false;
    current_ = TreeManager::kind_at(static_cast<int>(current_) + direction);
    tree_name_->setText(TreeManager::name(current_));
    rebuild_scene();
}

void MainWindow::request_insert(int value) {
    enqueue([this, value] {
        manager_.insert(value);
        animate_insert();
    });
}

void MainWindow::request_random() {
    int count = random_count_->value();
    int lo = range_lo_->value();
    int hi = range_hi_->value();
    enqueue([this, count, lo, hi] {
        manager_.insert_random(count, lo, hi);
        animate_insert();
    });
}

void MainWindow::request_erase(int value) {
    enqueue([this, value] {
        if (!manager_.contains(value)) {
            finish_operation();
            return;
        }
        NodeItem* victim = find_node(value);
        if (!victim) {
            manager_.erase(value);
            rebuild_scene();
            finish_operation();
            return;
        }

        NodeItem* successor = nullptr;
        if (current_ == TreeKind::kAvl || current_ == TreeKind::kRedBlack) {
            successor = find_successor(victim);
        }
        if (successor && successor != victim) {
            successor->set_highlight(true);
            QPointer<NodeItem> succ_guard(successor);
            QPointer<NodeItem> victim_guard(victim);
            QPointF from = successor->pos();
            QPointF to = victim->pos();
            int key = successor->keys()[0];
            QTimer::singleShot(1900, this,
                               [this, succ_guard, victim_guard, from, to, key] {
                if (!succ_guard || !victim_guard) return;

                FlyKeyItem* fly = new FlyKeyItem(QString::number(key));
                fly->setZValue(40);
                fly->setPos(from);
                scene_->addItem(fly);

                QPropertyAnimation* move = new QPropertyAnimation(fly, "pos", fly);
                move->setDuration(500);
                move->setStartValue(from);
                move->setEndValue(to);
                move->setEasingCurve(QEasingCurve::OutCubic);
                connect(move, &QPropertyAnimation::finished, this, [this, fly] {
                    QPropertyAnimation* fade =
                        new QPropertyAnimation(fly, "opacity", fly);
                    fade->setDuration(200);
                    fade->setStartValue(1.0);
                    fade->setEndValue(0.0);
                    connect(fade, &QPropertyAnimation::finished,
                            fly, &QObject::deleteLater);
                    fade->start();
                });
                move->start();

                QPropertyAnimation* fade = new QPropertyAnimation(
                    succ_guard.data(), "opacity", succ_guard.data());
                fade->setDuration(500);
                fade->setStartValue(succ_guard->opacity());
                fade->setEndValue(0.0);
                fade->start();
            });
        }

        KrakenItem* kraken = new KrakenItem(victim);
        kraken->setPos(victim->pos());
        scene_->addItem(kraken);
        connect(kraken, &KrakenItem::finished, this, [this, value] {
            manager_.erase(value);
            rebuild_scene();
            finish_operation();
        }, Qt::QueuedConnection);
    });
}

NodeItem* MainWindow::find_node(int value) const {
    for (NodeItem* item : nodes_) {
        for (int key : item->keys()) {
            if (key == value) return item;
        }
    }
    return nullptr;
}

NodeItem* MainWindow::find_successor(NodeItem* victim) const {
    snapshotNode* snap = manager_.snapshot(current_);
    treeLayout layout = build_layout(snap);
    delete snap;

    int vi = -1;
    for (size_t i = 0; i < layout.nodes.size(); ++i) {
        if (std::abs(layout.nodes[i].x - victim->pos().x()) < 0.5 &&
            std::abs(layout.nodes[i].y - victim->pos().y()) < 0.5) {
            vi = static_cast<int>(i);
            break;
        }
    }
    if (vi < 0 || layout.nodes[vi].children.size() != 2) return nullptr;

    int cur = layout.nodes[vi].children[1];
    while (!layout.nodes[cur].children.empty() &&
           layout.nodes[layout.nodes[cur].children[0]].x < layout.nodes[cur].x) {
        cur = layout.nodes[cur].children[0];
    }

    const layoutNode& sn = layout.nodes[cur];
    for (NodeItem* item : nodes_) {
        if (std::abs(item->pos().x() - sn.x) < 0.5 &&
            std::abs(item->pos().y() - sn.y) < 0.5) {
            return item;
        }
    }
    return nullptr;
}