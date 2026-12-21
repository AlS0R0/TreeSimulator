#pragma once

#include <QObject>
#include <QPair>
#include <QVariantList>
#include <QVariantMap>
#include <QVector>

#include "tree_manager.h"

struct snapshotNode;

class WebBridge : public QObject {
    Q_OBJECT

public:
    explicit WebBridge(QObject* parent = nullptr);

    Q_INVOKABLE QVariantMap set_tree(const QString& kind);
    Q_INVOKABLE QVariantMap insert(int value);
    Q_INVOKABLE QVariantMap erase(int value);
    Q_INVOKABLE QVariantMap random(int count, int lo, int hi);
    Q_INVOKABLE QVariantMap reset();
    Q_INVOKABLE QVariantMap splay(int value);
    Q_INVOKABLE QVariantMap search(int value);
    Q_INVOKABLE QVariantMap split(int value);
    Q_INVOKABLE QVariantMap merge(int root_a, int root_b);

private:
    static TreeKind kind_from_string(const QString& kind);
    static QString kind_to_string(TreeKind kind);
    QVariantMap state();
    int build(const snapshotNode* n);
    int match_id(const std::vector<int>& keys);

    TreeManager manager_;
    TreeKind kind_ = TreeKind::kAvl;
    QVariantList nodes_;
    QVector<QPair<int, QVector<int>>> prev_;
    QVector<bool> used_;
    int next_id_ = 1;
};
