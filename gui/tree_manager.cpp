#include "tree_manager.h"

#include "treeSnapshot.h"

#include <algorithm>
#include <functional>

TreeManager::TreeManager() : rng_(std::random_device{}()) {}

QString TreeManager::name(TreeKind kind) {
    switch (kind) {
    case TreeKind::kAvl: return QStringLiteral("AVL-дерево");
    case TreeKind::kRedBlack: return QStringLiteral("Красно-чёрное дерево");
    case TreeKind::kBTree: return QStringLiteral("B-дерево");
    case TreeKind::kSplay: return QStringLiteral("Splay-дерево");
    case TreeKind::kTreap: return QStringLiteral("Декартово дерево");
    case TreeKind::kImplicitTreap: return QStringLiteral("Неявное декартово дерево");
    }
    return QString();
}

TreeKind TreeManager::kind_at(int index) {
    int normalized = (index % kTreeCount + kTreeCount) % kTreeCount;
    return static_cast<TreeKind>(normalized);
}

void TreeManager::insert(int value) {
    if (avl_.exist(value)) return;
    avl_.insert(value);
    rb_.insert(value);
    b_.insert(value);
    splay_.insert(value);
    treap_.insert(value);
    implicit_.insert(implicit_size_, value);
    ++implicit_size_;
}

bool TreeManager::erase(int value) {
    if (!avl_.exist(value)) return false;

    avl_.erase(value);
    rb_.erase(value);
    b_.erase(value);
    splay_.erase(value);
    treap_.erase(value);

    int pos = implicit_.indexOf(value);
    if (pos >= 0) {
        implicit_.erase(pos);
        --implicit_size_;
    }
    return true;
}

void TreeManager::insert_random(int count, int lo, int hi) {
    lo = std::clamp(lo, -1000000, 1000000);
    hi = std::clamp(hi, -1000000, 1000000);
    if (lo > hi) std::swap(lo, hi);

    std::uniform_int_distribution<int> dist(lo, hi);
    for (int i = 0; i < count; ++i) {
        insert(dist(rng_));
    }
}

bool TreeManager::contains(int value) {
    return avl_.exist(value);
}

bool TreeManager::exist(TreeKind kind, int value) {
    switch (kind) {
    case TreeKind::kAvl: return avl_.exist(value);
    case TreeKind::kRedBlack: return rb_.exist(value);
    case TreeKind::kBTree: return b_.exist(value);
    case TreeKind::kSplay: return splay_.exist(value);
    case TreeKind::kTreap: return treap_.exist(value);
    case TreeKind::kImplicitTreap: return implicit_.indexOf(value) >= 0;
    }
    return false;
}

void TreeManager::splay(int value) {
    splay_.exist(value);
}

void TreeManager::reset() {
    std::vector<int> keys;
    std::function<void(const snapshotNode*)> collect = [&](const snapshotNode* n) {
        if (!n) return;
        for (int k : n->keys) keys.push_back(k);
        for (const snapshotNode* c : n->children) collect(c);
    };
    snapshotNode* root = avl_.snapshot();
    collect(root);
    delete root;
    for (int k : keys) erase(k);
}

snapshotNode* TreeManager::snapshot(TreeKind kind) const {
    switch (kind) {
    case TreeKind::kAvl: return avl_.snapshot();
    case TreeKind::kRedBlack: return rb_.snapshot();
    case TreeKind::kBTree: return b_.snapshot();
    case TreeKind::kSplay: return splay_.snapshot();
    case TreeKind::kTreap: return treap_.snapshot();
    case TreeKind::kImplicitTreap: return implicit_.snapshot();
    }
    return nullptr;
}