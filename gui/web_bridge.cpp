#include "web_bridge.h"

#include "treeSnapshot.h"

WebBridge::WebBridge(QObject* parent) : QObject(parent) {}

TreeKind WebBridge::kind_from_string(const QString& kind) {
    if (kind == QStringLiteral("rb")) return TreeKind::kRedBlack;
    if (kind == QStringLiteral("btree")) return TreeKind::kBTree;
    if (kind == QStringLiteral("splay")) return TreeKind::kSplay;
    if (kind == QStringLiteral("treap")) return TreeKind::kTreap;
    if (kind == QStringLiteral("implicit")) return TreeKind::kImplicitTreap;
    return TreeKind::kAvl;
}

QString WebBridge::kind_to_string(TreeKind kind) {
    switch (kind) {
    case TreeKind::kAvl: return QStringLiteral("avl");
    case TreeKind::kRedBlack: return QStringLiteral("rb");
    case TreeKind::kBTree: return QStringLiteral("btree");
    case TreeKind::kSplay: return QStringLiteral("splay");
    case TreeKind::kTreap: return QStringLiteral("treap");
    case TreeKind::kImplicitTreap: return QStringLiteral("implicit");
    }
    return QStringLiteral("avl");
}

int WebBridge::match_id(const std::vector<int>& keys) {
    int best = -1;
    int best_overlap = 0;
    for (int i = 0; i < prev_.size(); ++i) {
        if (used_[i]) continue;
        int overlap = 0;
        for (int k : keys) {
            if (prev_[i].second.contains(k)) ++overlap;
        }
        if (overlap > best_overlap) {
            best_overlap = overlap;
            best = i;
        }
    }
    if (best >= 0 && best_overlap > 0) {
        used_[best] = true;
        return prev_[best].first;
    }
    return next_id_++;
}

int WebBridge::build(const snapshotNode* n) {
    if (!n) return -1;
    const int id = kind_ == TreeKind::kBTree ? match_id(n->keys) : n->keys.front();
    QVariantMap m;
    m[QStringLiteral("id")] = id;
    QVariantList keys;
    for (int k : n->keys) keys << k;
    m[QStringLiteral("keys")] = keys;
    m[QStringLiteral("red")] = n->is_red;
    m[QStringLiteral("bnode")] = n->is_bnode;
    QVariantList children;
    for (const snapshotNode* c : n->children) {
        if (!c) {
            children << QVariant();
            continue;
        }
        children << QVariant(build(c));
    }
    m[QStringLiteral("children")] = children;
    nodes_ << m;
    return id;
}

QVariantMap WebBridge::state() {
    nodes_.clear();
    used_.assign(prev_.size(), false);
    QVariantList root_ids;
    for (snapshotNode* root : manager_.forest(kind_)) {
        const int root_id = build(root);
        if (root) root_ids << root_id;
        delete root;
    }
    prev_.clear();
    for (const QVariant& v : nodes_) {
        const QVariantMap m = v.toMap();
        QVector<int> keys;
        for (const QVariant& k : m[QStringLiteral("keys")].toList()) keys << k.toInt();
        prev_.append({m[QStringLiteral("id")].toInt(), keys});
    }
    QVariantMap out;
    out[QStringLiteral("tree")] = kind_to_string(kind_);
    out[QStringLiteral("nodes")] = nodes_;
    out[QStringLiteral("root")] = root_ids.isEmpty() ? QVariant() : root_ids.first();
    out[QStringLiteral("roots")] = root_ids;
    return out;
}

QVariantMap WebBridge::set_tree(const QString& kind) {
    kind_ = kind_from_string(kind);
    prev_.clear();
    next_id_ = 1;
    return state();
}

QVariantMap WebBridge::insert(int value) {
    manager_.insert(value);
    return state();
}

QVariantMap WebBridge::erase(int value) {
    manager_.erase(value);
    return state();
}

QVariantMap WebBridge::random(int count, int lo, int hi) {
    manager_.insert_random(count, lo, hi);
    return state();
}

QVariantMap WebBridge::reset() {
    manager_.reset();
    prev_.clear();
    next_id_ = 1;
    return state();
}

QVariantMap WebBridge::splay(int value) {
    manager_.splay(value);
    return state();
}

QVariantMap WebBridge::search(int value) {
    const bool found = manager_.exist(kind_, value);
    QVariantMap out = state();
    out[QStringLiteral("found")] = found;
    return out;
}

QVariantMap WebBridge::split(int value) {
    const bool ok = manager_.split(kind_, value);
    QVariantMap out = state();
    out[QStringLiteral("ok")] = ok;
    return out;
}

QVariantMap WebBridge::merge(int root_a, int root_b) {
    const bool ok = manager_.merge(kind_, root_a, root_b);
    QVariantMap out = state();
    out[QStringLiteral("ok")] = ok;
    return out;
}
