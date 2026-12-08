#include "splay.h"
#include "treeSnapshot.h"

// конструктор и деструктор
SplayTree::SplayTree() : root(nullptr) {}


SplayTree::~SplayTree() {
    clear(root);
}

// основные операции
bool SplayTree::exist(int value) {
    root = splay(root, value);
    return root && root->key == value;
}


void SplayTree::insert(int value) {
    if (!root) {
        root = new splayNode(value);
        return;
    }

    root = splay(root, value);
    if (root->key == value) return;

    splayNode* p = new splayNode(value);

    if (value < root->key) {
        p->left = root->left;
        p->right = root;
        root->left = nullptr;
    } else {
        p->right = root->right;
        p->left = root;
        root->right = nullptr;
    }

    root = p;
}


void SplayTree::erase(int value) {
    if (!root) return;

    root = splay(root, value);
    if (root->key != value) return;

    splayNode* Left = root->left;
    splayNode* Right = root->right;
    delete root;

    if (!Left) {
        root = Right;
        return;
    }

    root = splay(Left, value);
    root->right = Right;
}

// вспомогательные функции
void SplayTree::clear(splayNode* start) {
    if (!start) return;
    if (start->left) clear(start->left);
    if (start->right) clear(start->right);

    delete start;
    return;
}

splayNode* SplayTree::splay(splayNode* start, int k) {
    if (!start) return nullptr;

    splayNode header(0);
    splayNode* Left = &header;
    splayNode* Right = &header;

    while (start->key != k) {
        if (k < start->key) {
            if (!start->left) break;
            if (k < start->left->key) start = zig(start);
            if (!start->left) break;

            Right->left = start;
            Right = Right->left;
            start = start->left;
        } else {
            if (!start->right) break;
            if (k > start->right->key) start = zag(start);
            if (!start->right) break;

            Left->right = start;
            Left = Left->right;
            start = start->right;
        }
    }

    Left->right = start->left;
    Right->left = start->right;
    start->left = header.right;
    start->right = header.left;
    return start;
}


// повороты
splayNode* SplayTree::zig(splayNode* p) {
    if (!p) return nullptr;

    splayNode* tmp = p->left;
    p->left = tmp->right;
    tmp->right = p;
    return tmp;
}

splayNode* SplayTree::zag(splayNode* p) {
    if (!p) return nullptr;

    splayNode* tmp = p->right;
    p->right = tmp->left;
    tmp->left = p;
    return tmp;
}

snapshotNode* SplayTree::snapshot() const {
    struct Builder {
        static snapshotNode* build(splayNode* p) {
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

/*
splayNode* SplayTree:zigzig(splayNode* p) {
    if (!p) return nullptr;

    splayNode* tmp = zig(p);
    return zig(tmp);
}

splayNode* SplayTree:zagzag(splayNode* p) {
    if (!p) return nullptr;

    splayNode* tmp = zag(p);
    return zag(tmp);
}

splayNode* SplayTree::zigzag(splayNode* p) {
    if (!p) return nullptr;

    p->right = zig(p->right);
    return zag(p);
}

splayNode* SplayTree::zagzig(splayNode* p) {
    if (!p) return nullptr;

    p->left = zag(p->left);
    return zig(p);
}
*/
