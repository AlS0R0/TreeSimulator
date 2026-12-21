#include "implicitTreap.h"
#include "treeSnapshot.h"

#include <random>
#include <utility>

// функция приоритета
int getImplicitPriority() {
    static std::mt19937 rng(42);
    static std::uniform_int_distribution<int> dist(1, 1000000);

    return dist(rng);
}

// констуктор и деструктор
implicitTreap::implicitTreap() : root(nullptr) {}


implicitTreap::~implicitTreap() {
    clear(root);
}

// операции в неявном декартовом дереве
int implicitTreap::get(int pos) {
    implicitNode* p = getimplicitNode(root, pos);
    return p ? p->key : -1;
}

void implicitTreap::insert(int pos, int value) {

    auto p = split(root, pos);
    root = merge(merge(p.first, new implicitNode(value)), p.second);
}

int implicitTreap::indexOf(int value) {
    int n = size(root);
    for (int i = 0; i < n; ++i) {
        if (get(i) == value) return i;
    }
    return -1;
}

void implicitTreap::erase(int pos) {
    auto p1 = split(root, pos);
    auto p2 = split(p1.second, 1);

    clear(p2.first);

    root = merge(p1.first, p2.second);
}

bool implicitTreap::empty() const {
    return root == nullptr;
}


implicitNode* implicitTreap::split_off(int k) {
    auto p = split(root, k);
    root = p.first;
    return p.second;
}


implicitNode* implicitTreap::release_root() {
    implicitNode* r = root;
    root = nullptr;
    return r;
}


void implicitTreap::adopt_root(implicitNode* r) {
    clear(root);
    root = r;
}


// вспомогательные операции
void implicitTreap::clear(implicitNode* start) {
    if (!start) return;
    if (start->left) clear(start->left);
    if (start->right) clear(start->right);

    delete start;
    return;
}

implicitNode* implicitTreap::getimplicitNode(implicitNode* start, int pos) {
    while (start) {
        int left = size(start->left);

        if (left > pos) {
            start = start->left;
        } else if (left < pos) {
            pos -= left + 1;
            start = start->right;
        } else {
            return start;
        }
    }

    return nullptr;
}

void implicitTreap::update(implicitNode* p) {
    p->size = 1 + size(p->left) + size(p->right);
}

int implicitTreap::size(implicitNode* p) {
    if (!p) return 0;
    return p->size;
}

implicitNode* implicitTreap::merge(implicitNode* lhs, implicitNode* rhs) {
    if (!lhs || !rhs) {
        return lhs ? lhs : rhs;
    }

    if (lhs->priority > rhs->priority) {
        lhs->right = merge(lhs->right, rhs);
        update(lhs);
        return lhs;
    } else {
        rhs->left = merge(lhs, rhs->left);
        update(rhs);
        return rhs;
    }
}

std::pair<implicitNode*, implicitNode*> 
implicitTreap::split(implicitNode* start, int k) {
    if (!start) return {nullptr, nullptr};

    int left = size(start->left);

    if (k <= left) {
        auto p = split(start->left, k);
        start->left = p.second;
        update(start);
        return {p.first, start};
    } else {
        auto p = split(start->right, k - left - 1);
        start->right = p.first;
        update(start);
        return {start, p.second};
    }
}

snapshotNode* implicitTreap::snapshot() const {
    struct Builder {
        static snapshotNode* build(implicitNode* p) {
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
