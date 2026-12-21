#include "treap.h"
#include "treeSnapshot.h"

#include <random>
#include <utility>

int getPriority() {
    static std::mt19937 rng(42);
    static std::uniform_int_distribution<int> dist(1, 1000000);

    return dist(rng);
}


Treap::Treap() : root(nullptr) {}


Treap::~Treap() {
    clear(root);
}


bool Treap::exist(int value) {
    return find(root, value);
}


void Treap::insert(int value) {
    if (exist(value)) return;

    auto p = split(root, value);
    root = merge(merge(p.first, new treapNode(value)), p.second);
}


void Treap::erase(int value) {
    auto p1 = split(root, value);
    auto p2 = split(p1.second, value + 1);

    clear(p2.first);

    root = merge(p1.first, p2.second);
}


bool Treap::empty() const {
    return root == nullptr;
}


treapNode* Treap::split_off(int value) {
    auto p = split(root, value);
    root = p.first;
    return p.second;
}


treapNode* Treap::release_root() {
    treapNode* r = root;
    root = nullptr;
    return r;
}


void Treap::adopt_root(treapNode* r) {
    clear(root);
    root = r;
}


void Treap::clear(treapNode* start) {
    if (!start) return;
    if (start->left) clear(start->left);
    if (start->right) clear(start->right);

    delete start;
    return;
}


treapNode* Treap::merge(treapNode* lhs, treapNode* rhs) {
    if (!lhs || !rhs) {
        return lhs ? lhs : rhs;
    }

    if (lhs->priority > rhs->priority) {
        lhs->right = merge(lhs->right, rhs);
        return lhs;
    } else {
        rhs->left = merge(lhs, rhs->left);
        return rhs;
    }
}


std::pair<treapNode*, treapNode*> Treap::split(treapNode* root, int value) {
    if (!root) return {nullptr, nullptr};

    if (root->key < value) {
        auto p = split(root->right, value);
        root->right = p.first;
        return {root, p.second};
    } else {
        auto p = split(root->left, value);
        root->left = p.second;
        return {p.first, root};
    }
}


bool Treap::find(treapNode* start, int value) {
    if (!start) return false;

    while (start) {
        if (start->key > value) {
            start = start->left;
        } else if (start->key < value) {
            start = start->right;
        } else {
            return true;
        }
    }

    return false;
}

snapshotNode* Treap::snapshot() const {
    struct Builder {
        static snapshotNode* build(treapNode* p) {
            if (!p) return nullptr;
            snapshotNode* s = new snapshotNode();
            s->keys.push_back(p->key);
            s->children.push_back(build(p->left));
            s->children.push_back(build(p->right));
            return s;
        }
    };
    return Builder::build(root);
}
