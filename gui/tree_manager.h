#pragma once

#include "avlTree.h"
#include "rbTree.h"
#include "bTree.h"
#include "splay.h"
#include "treap.h"
#include "implicitTreap.h"

#include <QString>

#include <random>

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
    snapshotNode* snapshot(TreeKind kind) const;

private:
    avlTree avl_;
    rbTree rb_;
    bTree b_;
    SplayTree splay_;
    Treap treap_;
    implicitTreap implicit_;
    int implicit_size_ = 0;
    std::mt19937 rng_;
};