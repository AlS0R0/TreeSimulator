#pragma once

#include "avlTree.h"
#include "rbTree.h"
#include "bTree.h"
#include "splay.h"
#include "treap.h"
#include "implicitTreap.h"

#include <QString>

#include <memory>
#include <random>
#include <vector>

struct snapshotNode;

enum class TreeKind {
    kAvl,
    kRedBlack,
    kBTree,
    kSplay,
    kTreap,
    kImplicitTreap
};

class TreeManager {
public:
    static constexpr int kTreeCount = 6;

    TreeManager();

    static QString name(TreeKind kind);
    static TreeKind kind_at(int index);

    void insert(int value);
    bool erase(int value);
    void insert_random(int count, int lo, int hi);
    bool contains(int value);
    bool exist(TreeKind kind, int value);
    void splay(int value);
    void reset();
    bool split(TreeKind kind, int value);
    bool merge(TreeKind kind, int root_a, int root_b);
    int part_count(TreeKind kind) const;
    snapshotNode* snapshot(TreeKind kind) const;
    std::vector<snapshotNode*> forest(TreeKind kind) const;

private:
    void merge_treap_parts();
    void merge_implicit_parts();

    avlTree avl_;
    rbTree rb_;
    bTree b_;
    SplayTree splay_;
    Treap treap_;
    implicitTreap implicit_;
    std::vector<std::unique_ptr<Treap>> treap_extra_;
    std::vector<std::unique_ptr<implicitTreap>> implicit_extra_;
    int implicit_size_ = 0;
    std::mt19937 rng_;
};