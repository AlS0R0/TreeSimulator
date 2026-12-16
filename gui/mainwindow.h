#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>

#include <QQueue>
#include <QVector>

#include <functional>

#include "sea_bridge.h"
#include "tree_manager.h"

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class QLabel;
class QSlider;
class QSpinBox;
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
    QVector<SeaEdge> build_edges(const treeLayout& layout);
    void fit_view();
    void sync_zoom_slider();
    void enqueue(std::function<void()> op);
    void process_next();
    void finish_operation();
    void switch_tree(int direction);
    void request_insert(int value);
    void request_random();
    void request_erase(int value);
    const SeaNode* find_node(int value) const;
    const SeaNode* find_successor(const SeaNode* victim) const;

    Ui::MainWindow *ui;
    TreeManager manager_;
    TreeKind current_ = TreeKind::kAvl;
    SeaView* view_ = nullptr;
    QSlider* zoom_slider_ = nullptr;
    QLabel* tree_name_ = nullptr;
    QSpinBox* range_lo_ = nullptr;
    QSpinBox* range_hi_ = nullptr;
    QSpinBox* random_count_ = nullptr;
    QSpinBox* insert_value_ = nullptr;
    QSpinBox* erase_value_ = nullptr;
    QVector<SeaNode> nodes_;
    QVector<SeaEdge> edges_;
    QQueue<std::function<void()>> pending_;
    bool busy_ = false;
    int rebuild_id_ = 0;
    int next_node_id_ = 1;
    int erase_pending_ = 0;
};
#endif // MAINWINDOW_H
