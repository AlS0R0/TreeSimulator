#include "implicitTreap.h"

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

void implicitTreap::erase(int pos) {
    auto p1 = split(root, pos);
    auto p2 = split(p1.second, 1);

    clear(p2.first);

    root = merge(p1.first, p2.second);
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
