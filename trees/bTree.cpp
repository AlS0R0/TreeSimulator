#include "bTree.h"
#include "treeSnapshot.h"


// конструктор и деструктор
bTree::bTree() : root(nullptr) {}

bTree::~bTree() {
    clear(root);
}


// основные операции
bool bTree::exist(int value) {
    return find(root, value);
}

void bTree::insert(int value) {
    if (!root) {
        root = new bNode(true);
        root->keys.push_back(value);
        return;
    }

    if (root->keys.size() == 2 * kT - 1) {
        bNode* s = new bNode(false);
        s->children.push_back(root);
        splitChild(s, 0);
        root = s;
    }

    insertNonFull(root, value);
}

void bTree::erase(int value) {
    if (!root) return;

    erase(root, value);

    if (root->keys.empty()) {
        bNode* old = root;
        root = root->leaf ? nullptr : root->children[0];
        delete old;
    }
}


// вспомогательные операции
void bTree::clear(bNode* start) {
    if (!start) return;
    for (bNode* child : start->children) clear(child);
    delete start;
}

bool bTree::find(bNode* start, int value) {
    while (start) {
        int i = 0;
        while (i < start->keys.size() && start->keys[i] < value) ++i;

        if (i < start->keys.size() && start->keys[i] == value) {
            return true;
        }

        if (start->leaf) return false;
        start = start->children[i];
    }

    return false;
}

void bTree::splitChild(bNode* p, int i) {
    bNode* y = p->children[i];
    bNode* z = new bNode(y->leaf);
    int median = y->keys[kT - 1];

    for (int j = 0; j < kT - 1; ++j) {
        z->keys.push_back(y->keys[j + kT]);
    }

    if (!y->leaf) {
        for (int j = 0; j < kT; ++j) {
            z->children.push_back(y->children[j + kT]);
        }
        y->children.resize(kT);
    }

    y->keys.resize(kT - 1);
    p->keys.insert(p->keys.begin() + i, median);
    p->children.insert(p->children.begin() + i + 1, z);
}

void bTree::insertNonFull(bNode* p, int value) {
    int i = p->keys.size() - 1;

    if (p->leaf) {
        p->keys.push_back(0);

        while (i >= 0 && p->keys[i] > value) {
            p->keys[i + 1] = p->keys[i];
            --i;
        }
        p->keys[i + 1] = value;
    } else {
        while (i >= 0 && p->keys[i] > value) --i;
        ++i;

        if (p->children[i]->keys.size() == 2 * kT - 1) {
            splitChild(p, i);
            if (p->keys[i] < value) ++i;
        }

        insertNonFull(p->children[i], value);
    }
}

void bTree::erase(bNode* p, int value) {
    int idx = 0;

    while (idx < p->keys.size() && p->keys[idx] < value) ++idx;

    if (idx < p->keys.size() && p->keys[idx] == value) {
        if (p->leaf) {
            eraseFromLeaf(p, idx);
        } else {
            eraseFromNonLeaf(p, idx);
        }
        return;
    }

    if (p->leaf) return;

    bool last = (idx == p->keys.size());

    if (p->children[idx]->keys.size() < kT) {
        fill(p, idx);
    }

    if (last && idx > p->keys.size()) {
        erase(p->children[idx - 1], value);
    } else {
        erase(p->children[idx], value);
    }
}

void bTree::eraseFromLeaf(bNode* p, int idx) {
    p->keys.erase(p->keys.begin() + idx);
}

void bTree::eraseFromNonLeaf(bNode* p, int idx) {
    int value = p->keys[idx];

    if (p->children[idx]->keys.size() >= kT) {

        int pred = predecessor(p, idx);
        p->keys[idx] = pred;
        erase(p->children[idx], pred);
    } else if (p->children[idx + 1]->keys.size() >= kT) {

        int succ = successor(p, idx);
        p->keys[idx] = succ;
        erase(p->children[idx + 1], succ);
    } else {

        merge(p, idx);
        erase(p->children[idx], value);
    }
}

int bTree::predecessor(bNode* p, int idx) {
    bNode* curr = p->children[idx];

    while (!curr->leaf) {
        curr = curr->children.back();
    }

    return curr->keys.back();
}

int bTree::successor(bNode* p, int idx) {
    bNode* curr = p->children[idx + 1];

    while (!curr->leaf) {
        curr = curr->children[0];
    }

    return curr->keys[0];
}

void bTree::fill(bNode* p, int idx) {
    if (idx != 0 && p->children[idx - 1]->keys.size() >= kT) {
        borrowFromPrev(p, idx);
    } else if (idx != p->keys.size() &&
               p->children[idx + 1]->keys.size() >= kT) {
        borrowFromNext(p, idx);
    } else {

        if (idx != p->keys.size()) {
            merge(p, idx);
        } else {
            merge(p, idx - 1);
        }
    }
}

void bTree::borrowFromPrev(bNode* p, int idx) {
    bNode* child = p->children[idx];
    bNode* sibling = p->children[idx - 1];

    child->keys.insert(child->keys.begin(), p->keys[idx - 1]);

    if (!child->leaf) {
        child->children.insert(child->children.begin(),
                               sibling->children.back());
        sibling->children.pop_back();
    }

    p->keys[idx - 1] = sibling->keys.back();
    sibling->keys.pop_back();
}

void bTree::borrowFromNext(bNode* p, int idx) {
    bNode* child = p->children[idx];
    bNode* sibling = p->children[idx + 1];

    child->keys.push_back(p->keys[idx]);

    if (!child->leaf) {
        child->children.push_back(sibling->children[0]);
        sibling->children.erase(sibling->children.begin());
    }

    p->keys[idx] = sibling->keys[0];
    sibling->keys.erase(sibling->keys.begin());
}

void bTree::merge(bNode* p, int idx) {
    bNode* child = p->children[idx];
    bNode* sibling = p->children[idx + 1];

    child->keys.push_back(p->keys[idx]);
    for (int key : sibling->keys) {
        child->keys.push_back(key);
    }

    if (!child->leaf) {
        for (bNode* grandchild : sibling->children) {
            child->children.push_back(grandchild);
        }
    }

    p->keys.erase(p->keys.begin() + idx);
    p->children.erase(p->children.begin() + idx + 1);

    delete sibling;
}

// снимок
snapshotNode* bTree::snapshot() const {
    struct Builder {
        static snapshotNode* build(bNode* p) {
            if (!p) return nullptr;
            snapshotNode* s = new snapshotNode();
            s->keys = p->keys;
            s->is_bnode = true;
            for (bNode* child : p->children) {
                s->children.push_back(build(child));
            }
            return s;
        }
    };
    return Builder::build(root);
}
