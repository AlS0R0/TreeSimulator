#include "tree_manager.h"

#include "treeSnapshot.h"

#include <algorithm>
#include <functional>

static std::vector<int> snapshot_keys(snapshotNode* root) {
    std::vector<int> keys;
    std::function<void(const snapshotNode*)> collect = [&](const snapshotNode* n) {
        if (!n) return;
        for (int k : n->keys) keys.push_back(k);
        for (const snapshotNode* c : n->children) collect(c);
    };
    collect(root);
    delete root;
    return keys;
}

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
    if (!treap_extra_.empty() || !implicit_extra_.empty()) return;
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
    if (!treap_extra_.empty() || !implicit_extra_.empty()) return false;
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
    if (!treap_extra_.empty() || !implicit_extra_.empty()) return;
    lo = std::clamp(lo, -1000000, 1000000);
    hi = std::clamp(hi, -1000000, 1000000);
    if (lo > hi) std::swap(lo, hi);
    int width = hi - lo + 1;
    count = std::clamp(count, 0, width);
    if (count == 0) return;

    if (width <= count * 4) {
        std::vector<int> free;
        for (int v = lo; v <= hi; ++v) {
            if (!avl_.exist(v)) free.push_back(v);
        }
        std::shuffle(free.begin(), free.end(), rng_);
        int take = std::min(count, static_cast<int>(free.size()));
        for (int i = 0; i < take; ++i) insert(free[i]);
        return;
    }

    std::uniform_int_distribution<int> dist(lo, hi);
    int added = 0;
    for (int attempts = 0; added < count && attempts < count * 20; ++attempts) {
        int value = dist(rng_);
        if (avl_.exist(value)) continue;
        insert(value);
        ++added;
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
    case TreeKind::kTreap: {
        if (treap_.exist(value)) return true;
        for (const auto& p : treap_extra_) if (p->exist(value)) return true;
        return false;
    }
    case TreeKind::kImplicitTreap: {
        if (implicit_.indexOf(value) >= 0) return true;
        for (const auto& p : implicit_extra_) if (p->indexOf(value) >= 0) return true;
        return false;
    }
    }
    return false;
}

void TreeManager::splay(int value) {
    splay_.exist(value);
}

void TreeManager::reset() {
    merge_treap_parts();
    merge_implicit_parts();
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

std::vector<snapshotNode*> TreeManager::forest(TreeKind kind) const {
    std::vector<snapshotNode*> out;
    out.push_back(snapshot(kind));
    if (kind == TreeKind::kTreap)
        for (const auto& p : treap_extra_) out.push_back(p->snapshot());
    if (kind == TreeKind::kImplicitTreap)
        for (const auto& p : implicit_extra_) out.push_back(p->snapshot());
    return out;
}

int TreeManager::part_count(TreeKind kind) const {
    if (kind == TreeKind::kTreap) return 1 + static_cast<int>(treap_extra_.size());
    if (kind == TreeKind::kImplicitTreap) return 1 + static_cast<int>(implicit_extra_.size());
    return 1;
}

bool TreeManager::split(TreeKind kind, int value) {
    if (kind == TreeKind::kTreap) {
        if (!treap_extra_.empty() || treap_.empty()) return false;
        treapNode* right = treap_.split_off(value);
        if (!right) return false;
        if (treap_.empty()) {
            treap_.adopt_root(right);
            return false;
        }
        auto part = std::make_unique<Treap>();
        part->adopt_root(right);
        treap_extra_.push_back(std::move(part));
        return true;
    }
    if (kind == TreeKind::kImplicitTreap) {
        if (!implicit_extra_.empty()) return false;
        if (value <= 0 || value >= implicit_size_) return false;
        implicitNode* right = implicit_.split_off(value);
        if (!right) return false;
        auto part = std::make_unique<implicitTreap>();
        part->adopt_root(right);
        implicit_extra_.push_back(std::move(part));
        return true;
    }
    return false;
}

bool TreeManager::merge(TreeKind kind, int root_a, int root_b) {
    if (kind == TreeKind::kTreap && treap_extra_.size() == 1) {
        const std::vector<int> ka = snapshot_keys(treap_.snapshot());
        const std::vector<int> kb = snapshot_keys(treap_extra_[0]->snapshot());
        if (ka.empty() || kb.empty()) return false;
        const int ra = ka.front();
        const int rb = kb.front();
        if (!((ra == root_a && rb == root_b) || (ra == root_b && rb == root_a))) return false;
        const int amin = *std::min_element(ka.begin(), ka.end());
        const int amax = *std::max_element(ka.begin(), ka.end());
        const int bmin = *std::min_element(kb.begin(), kb.end());
        const int bmax = *std::max_element(kb.begin(), kb.end());
        if (amax >= bmin && bmax >= amin) return false;
        merge_treap_parts();
        return true;
    }
    if (kind == TreeKind::kImplicitTreap && implicit_extra_.size() == 1) {
        const std::vector<int> ka = snapshot_keys(implicit_.snapshot());
        const std::vector<int> kb = snapshot_keys(implicit_extra_[0]->snapshot());
        if (ka.empty() || kb.empty()) return false;
        const int ra = ka.front();
        const int rb = kb.front();
        if (!((ra == root_a && rb == root_b) || (ra == root_b && rb == root_a))) return false;
        if (ra == root_a) {
            merge_implicit_parts();
        } else {
            implicit_.adopt_root(implicitTreap::merge(implicit_extra_[0]->release_root(),
                                                      implicit_.release_root()));
            implicit_extra_.clear();
        }
        return true;
    }
    return false;
}

void TreeManager::merge_treap_parts() {
    if (treap_extra_.empty()) return;
    Treap* extra = treap_extra_[0].get();
    const std::vector<int> ka = snapshot_keys(treap_.snapshot());
    const std::vector<int> kb = snapshot_keys(extra->snapshot());
    Treap* left = &treap_;
    Treap* right = extra;
    if (!ka.empty() && !kb.empty() &&
        *std::max_element(ka.begin(), ka.end()) > *std::min_element(kb.begin(), kb.end())) {
        left = extra;
        right = &treap_;
    }
    treap_.adopt_root(Treap::merge(left->release_root(), right->release_root()));
    treap_extra_.clear();
}

void TreeManager::merge_implicit_parts() {
    if (implicit_extra_.empty()) return;
    implicit_.adopt_root(implicitTreap::merge(implicit_.release_root(),
                                              implicit_extra_[0]->release_root()));
    implicit_extra_.clear();
}