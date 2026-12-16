#include "mainwindow.h"
#include "./ui_mainwindow.h"

#include "sea_bridge.h"
#include "sea_view.h"
#include "tree_layout.h"
#include "treeSnapshot.h"

#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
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

QString node_signature(const SeaNode& node) {
    QString signature;
    for (int key : node.keys) {
        signature += QString::number(key) + ',';
    }
    return signature;
}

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
        "QScrollBar::horizontal { background: rgba(8, 26, 52, 120); height: 8px; }"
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

    connect(view_->bridge(), &SeaBridge::key_clicked, this, [this](int key) {
        request_erase(key);
    });
    connect(view_->bridge(), &SeaBridge::kraken_finished, this, [this] {
        manager_.erase(erase_pending_);
        rebuild_scene();
        finish_operation();
    });
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::build_ui() {
    QWidget* central = ui->centralwidget;
    view_ = new SeaView(central);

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
    view_->bridge()->set_animating(false);

    snapshotNode* snap = manager_.snapshot(current_);
    treeLayout layout = build_layout(snap);
    delete snap;

    nodes_.clear();
    bool rb_mode = current_ == TreeKind::kRedBlack;
    for (const layoutNode& node : layout.nodes) {
        SeaNode state;
        state.id = next_node_id_++;
        state.keys = QVector<int>(node.keys.begin(), node.keys.end());
        state.x = node.x;
        state.y = node.y;
        state.width = node.width;
        state.is_rect = node.is_rect;
        state.is_red = node.is_red;
        state.rb_mode = rb_mode;
        nodes_.push_back(state);
    }
    edges_ = build_edges(layout);
    view_->bridge()->reset(nodes_, edges_);
    fit_view();
    view_->bridge()->set_animating(true);
}

void MainWindow::animate_insert() {
    snapshotNode* snap = manager_.snapshot(current_);
    treeLayout layout = build_layout(snap);
    delete snap;

    int id = ++rebuild_id_;
    bool rb_mode = current_ == TreeKind::kRedBlack;
    SeaBridge* bridge = view_->bridge();
    bridge->edges()->set_opacity(0.0);

    std::map<QString, QVector<int>> old_by_key;
    for (const SeaNode& node : nodes_) {
        old_by_key[node_signature(node)].push_back(node.id);
    }

    QVector<SeaNode> new_nodes;
    QVector<int> spawned;
    for (const layoutNode& node : layout.nodes) {
        QString signature = key_signature(node.keys);
        SeaNode state;
        state.keys = QVector<int>(node.keys.begin(), node.keys.end());
        state.x = node.x;
        state.y = node.y;
        state.width = node.width;
        state.is_rect = node.is_rect;
        state.is_red = node.is_red;
        state.rb_mode = rb_mode;

        auto it = old_by_key.find(signature);
        if (it != old_by_key.end() && !it->second.isEmpty()) {
            state.id = it->second.takeFirst();
            bridge->nodes()->update(state.id, state.x, state.y, state.is_red);
        } else {
            state.id = next_node_id_++;
            SeaNode spawn = state;
            spawn.y += 70;
            bridge->nodes()->append(spawn, 0.0);
            spawned.push_back(state.id);
        }
        new_nodes.push_back(state);
    }

    for (auto& entry : old_by_key) {
        for (int old_id : entry.second) {
            bridge->nodes()->set_opacity(old_id, 0.0);
            QTimer::singleShot(260, this, [this, old_id, id] {
                if (id != rebuild_id_) return;
                view_->bridge()->nodes()->remove(old_id);
            });
        }
    }

    if (!spawned.isEmpty()) {
        QTimer::singleShot(30, this, [this, spawned, new_nodes, id] {
            if (id != rebuild_id_) return;
            for (const SeaNode& node : new_nodes) {
                if (std::find(spawned.begin(), spawned.end(), node.id) ==
                    spawned.end()) {
                    continue;
                }
                view_->bridge()->nodes()->update(node.id, node.x, node.y,
                                                 node.is_red);
                view_->bridge()->nodes()->set_opacity(node.id, 1.0);
            }
        });
    }

    nodes_ = new_nodes;

    QTimer::singleShot(kGlideMs + 30, this, [this, layout, id] {
        if (id != rebuild_id_) return;
        edges_ = build_edges(layout);
        view_->bridge()->edges()->reset(edges_, 0.0);
        view_->bridge()->edges()->set_opacity(1.0);
        fit_view();
        finish_operation();
    });
}

QVector<SeaEdge> MainWindow::build_edges(const treeLayout& layout) {
    QVector<SeaEdge> edges;
    for (size_t i = 0; i < layout.nodes.size(); ++i) {
        const layoutNode& parent = layout.nodes[i];
        double parent_bottom = parent.y
                               + (parent.is_rect ? kRectHeight / 2 : kNodeRadius);
        for (size_t j = 0; j < parent.children.size(); ++j) {
            const layoutNode& child = layout.nodes[parent.children[j]];
            double child_top = child.y
                               - (child.is_rect ? kRectHeight / 2 : kNodeRadius);
            SeaEdge edge;
            edge.x1 = parent.anchors[j];
            edge.y1 = parent_bottom;
            edge.x2 = child.x;
            edge.y2 = child_top;
            edges.push_back(edge);
        }
    }
    return edges;
}

void MainWindow::fit_view() {
    if (nodes_.isEmpty()) {
        view_->reset_view();
        sync_zoom_slider();
        return;
    }

    QRectF bounds;
    for (const SeaNode& node : nodes_) {
        double w = node.is_rect ? node.width : kNodeRadius * 2;
        double h = node.is_rect ? kRectHeight : kNodeRadius * 2;
        bounds |= QRectF(node.x - w / 2, node.y - h / 2, w, h);
    }
    view_->fit(bounds.adjusted(-80, -80, 80, 80));
    sync_zoom_slider();
}

void MainWindow::sync_zoom_slider() {
    double z = view_->zoom();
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
        const SeaNode* victim = find_node(value);
        if (!victim) {
            manager_.erase(value);
            rebuild_scene();
            finish_operation();
            return;
        }

        const SeaNode* successor = nullptr;
        if (current_ == TreeKind::kAvl || current_ == TreeKind::kRedBlack) {
            successor = find_successor(victim);
        }
        if (successor && successor->id != victim->id) {
            int succ_id = successor->id;
            QPointF from(successor->x, successor->y);
            QPointF to(victim->x, victim->y);
            int key = successor->keys[0];
            view_->bridge()->nodes()->set_highlight(succ_id, true);
            QTimer::singleShot(1900, this, [this, succ_id, from, to, key] {
                view_->bridge()->spawn_fly(from.x(), from.y(), to.x(), to.y(),
                                           QString::number(key));
                view_->bridge()->nodes()->set_opacity(succ_id, 0.0);
            });
        }

        erase_pending_ = value;
        view_->bridge()->spawn_kraken(victim->x, victim->y, victim->id);
    });
}

const SeaNode* MainWindow::find_node(int value) const {
    for (const SeaNode& node : nodes_) {
        for (int key : node.keys) {
            if (key == value) return &node;
        }
    }
    return nullptr;
}

const SeaNode* MainWindow::find_successor(const SeaNode* victim) const {
    snapshotNode* snap = manager_.snapshot(current_);
    treeLayout layout = build_layout(snap);
    delete snap;

    int vi = -1;
    for (size_t i = 0; i < layout.nodes.size(); ++i) {
        if (std::abs(layout.nodes[i].x - victim->x) < 0.5 &&
            std::abs(layout.nodes[i].y - victim->y) < 0.5) {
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
    for (const SeaNode& node : nodes_) {
        if (std::abs(node.x - sn.x) < 0.5 && std::abs(node.y - sn.y) < 0.5) {
            return &node;
        }
    }
    return nullptr;
}
