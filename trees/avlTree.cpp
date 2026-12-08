#include "avlTree.h"
#include "treeSnapshot.h"

#include <random>
#include <utility>
#include <string>
#include <cmath>
#include <algorithm>


// конструктор и деструктор
avlTree::avlTree() : root(nullptr) {}

avlTree::~avlTree() {
    clear(root);
}


// операции в дереве
bool avlTree::exist(int value) {
    return find(root, value);
}

void avlTree::insert(int value) {
    root = insert(root, value);
}

void avlTree::erase(int value) {
    root = erase(root, value);
}


// приватные вспомогательные операции
void avlTree::clear(Node* start) {
    if (!start) return;
    if (start->left) clear(start->left);
    if (start->right) clear(start->right);

    delete start;
    return;
}

bool avlTree::find(Node* start, int value) {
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

Node* avlTree::insert(Node* p, int value) {
    if (!p) return new Node(value);

    int curr = p->key;

    if (value < curr) {
        p->left = insert(p->left, value);
    } else {
        p->right = insert(p->right, value);
    }

    return balance(p);
}

Node* avlTree::erase(Node* p, int value) {
    if (!p) return nullptr;

    int curr = p->key;

    if (value == curr) {
        if (!p->right) {
            Node* left = p->left;
            delete p;
            return left;
        }

        Node* tmp = next(p);
        p->key = tmp->key;
        p->right = erase(p->right, tmp->key);

    } else if (value < curr) {
        p->left = erase(p->left, value);
    } else {
        p->right = erase(p->right, value);
    }

    return balance(p);
}

Node* avlTree::next(Node* p) {
    Node* start = p->right;

    if (!start) return nullptr;

    while (start->left) {
        start = start->left;
    }

    return start;
}


// операции для балансировки
int avlTree::height(Node* p) {
    if (!p) return -1;
    return p->height;
}

int avlTree::diff(Node* p) {
    if (!p) return 0;
    return height(p->left) - height(p->right);
}

Node* avlTree::balance(Node* p) {
    if (!p) return nullptr;
    fix(p);

    if (diff(p) > 1) {
        if (diff(p->left) < 0) return LRr(p);
        return Rr(p);
    } else if (diff(p) < -1) {
        if (diff(p->right) > 0) return RLr(p);
        return Lr(p);
    }

    return p;
}

void avlTree::fix(Node* p) {
    if (!p) return;
    p->height = 1 + std::max(height(p->left), height(p->right));
}


// повороты
Node* avlTree::Lr(Node* p) {
    if (!p) return nullptr;

    Node* tmp = p->right;
    p->right = tmp->left;
    tmp->left = p; 

    fix(p);
    fix(tmp);
    return tmp;
}

Node* avlTree::Rr(Node* p) {
    if (!p) return nullptr;

    Node* tmp = p->left;
    p->left = tmp->right;
    tmp->right = p;

    fix(p);
    fix(tmp);
    return tmp;
}

Node* avlTree::LRr(Node* p) {
    if (!p) return nullptr;

    p->left = Lr(p->left);
    return Rr(p);
}

Node* avlTree::RLr(Node* p) {
    if (!p) return nullptr;

    p->right = Rr(p->right);
    return Lr(p);
}

snapshotNode* avlTree::snapshot() const {
    struct Builder {
        static snapshotNode* build(Node* p) {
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
