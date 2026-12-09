#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>

#include <QQueue>
#include <QVector>

#include <functional>

#include "tree_manager.h"

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class QGraphicsScene;
class EdgeItem;
class QLabel;
class QSlider;
class QSpinBox;
class NodeItem;
class SeaView;
struct treeLayout;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

private:
    void build_ui();
    void rebuild_scene();
    void animate_insert();
    void make_edges(const treeLayout& layout);
    void fit_view();
    void sync_zoom_slider();
    void enqueue(std::function<void()> op);
    void process_next();
    void finish_operation();
    void switch_tree(int direction);
    void request_insert(int value);
    void request_random();
    void request_erase(int value);
    NodeItem* find_node(int value) const;
    NodeItem* find_successor(NodeItem* victim) const;

    Ui::MainWindow *ui;
    TreeManager manager_;
    TreeKind current_ = TreeKind::kAvl;
    SeaView* view_ = nullptr;
    QGraphicsScene* scene_ = nullptr;
    QSlider* zoom_slider_ = nullptr;
    QLabel* tree_name_ = nullptr;
    QSpinBox* range_lo_ = nullptr;
    QSpinBox* range_hi_ = nullptr;
    QSpinBox* random_count_ = nullptr;
    QSpinBox* insert_value_ = nullptr;
    QSpinBox* erase_value_ = nullptr;
    QVector<NodeItem*> nodes_;
    QVector<EdgeItem*> edges_;
    QQueue<std::function<void()>> pending_;
    bool busy_ = false;
    int rebuild_id_ = 0;
};
#endif // MAINWINDOW_H