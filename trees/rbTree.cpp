#include "rbTree.h"
#include "treeSnapshot.h"


// конструктор и деструктор
rbTree::rbTree() {
    nil = new rbNode(0);
    nil->is_red = false;
    nil->parent = nil;
    nil->left = nil;
    nil->right = nil;
    root = nil;
}

rbTree::~rbTree() {
    clear(root);
    delete nil;
}


// основные функции
bool rbTree::exist(int value) {
    return find(value) != nil;
}

void rbTree::insert(int value) {
    rbNode* y = nil;
    rbNode* x = root;

    while (x != nil) {
        y = x;

        if (value < x->key) {
            x = x->left;
        } else {
            x = x->right;
        }
    }

    rbNode* z = new rbNode(value);
    z->parent = y;
    z->left = nil;
    z->right = nil;

    if (y == nil) {
        root = z;
    } else if (value < y->key) {
        y->left = z;
    } else {
        y->right = z;
    }

    insertFixup(z);
}

void rbTree::erase(int value) {
    rbNode* z = find(value);
    if (z == nil) return;

    rbNode* y = z;
    bool y_was_red = y->is_red;
    rbNode* x = nil;

    if (z->left == nil) {
        x = z->right;
        transplant(z, z->right);
    } else if (z->right == nil) {
        x = z->left;
        transplant(z, z->left);
    } else {
        y = minimum(z->right);
        y_was_red = y->is_red;
        x = y->right;

        if (y->parent == z) {
            x->parent = y;
        } else {
            transplant(y, y->right);
            y->right = z->right;
            y->right->parent = y;
        }

        transplant(z, y);
        y->left = z->left;
        y->left->parent = y;
        y->is_red = z->is_red;
    }

    delete z;

    if (!y_was_red) {
        eraseFixup(x);
    }
}


// вспомогательные
void rbTree::clear(rbNode* start) {
    if (start == nil) return;
    clear(start->left);
    clear(start->right);
    delete start;
}

rbNode* rbTree::find(int value) {
    rbNode* x = root;

    while (x != nil && x->key != value) {
        if (value < x->key) {
            x = x->left;
        } else {
            x = x->right;
        }
    }

    return x;
}

rbNode* rbTree::minimum(rbNode* start) {
    while (start->left != nil) {
        start = start->left;
    }
    return start;
}

void rbTree::transplant(rbNode* u, rbNode* v) {
    if (u->parent == nil) {
        root = v;
    } else if (u == u->parent->left) {
        u->parent->left = v;
    } else {
        u->parent->right = v;
    }
    v->parent = u->parent;
}

void rbTree::Lr(rbNode* x) {
    rbNode* y = x->right;
    x->right = y->left;

    if (y->left != nil) {
        y->left->parent = x;
    }

    y->parent = x->parent;

    if (x->parent == nil) {
        root = y;
    } else if (x == x->parent->left) {
        x->parent->left = y;
    } else {
        x->parent->right = y;
    }

    y->left = x;
    x->parent = y;
}

void rbTree::Rr(rbNode* x) {
    rbNode* y = x->left;
    x->left = y->right;

    if (y->right != nil) {
        y->right->parent = x;
    }

    y->parent = x->parent;

    if (x->parent == nil) {
        root = y;
    } else if (x == x->parent->right) {
        x->parent->right = y;
    } else {
        x->parent->left = y;
    }

    y->right = x;
    x->parent = y;
}

void rbTree::insertFixup(rbNode* z) {
    while (z->parent->is_red) {
        if (z->parent == z->parent->parent->left) {
            rbNode* y = z->parent->parent->right;

            if (y->is_red) {
                z->parent->is_red = false;
                y->is_red = false;
                z->parent->parent->is_red = true;
                z = z->parent->parent;
            } else {
                if (z == z->parent->right) {
                    z = z->parent;
                    Lr(z);
                }

                z->parent->is_red = false;
                z->parent->parent->is_red = true;
                Rr(z->parent->parent);
            }
        } else {
            rbNode* y = z->parent->parent->left;

            if (y->is_red) {
                z->parent->is_red = false;
                y->is_red = false;
                z->parent->parent->is_red = true;
                z = z->parent->parent;
            } else {
                if (z == z->parent->left) {
                    z = z->parent;
                    Rr(z);
                }

                z->parent->is_red = false;
                z->parent->parent->is_red = true;
                Lr(z->parent->parent);
            }
        }
    }

    root->is_red = false;
}

void rbTree::eraseFixup(rbNode* x) {
    while (x != root && !x->is_red) {
        if (x == x->parent->left) {
            rbNode* w = x->parent->right;

            if (w->is_red) {
                w->is_red = false;
                x->parent->is_red = true;
                Lr(x->parent);
                w = x->parent->right;
            }

            if (!w->left->is_red && !w->right->is_red) {
                w->is_red = true;
                x = x->parent;
            } else {
                if (!w->right->is_red) {
                    w->left->is_red = false;
                    w->is_red = true;
                    Rr(w);
                    w = x->parent->right;
                }

                w->is_red = x->parent->is_red;
                x->parent->is_red = false;
                w->right->is_red = false;
                Lr(x->parent);
                x = root;
            }
        } else {
            rbNode* w = x->parent->left;

            if (w->is_red) {
                w->is_red = false;
                x->parent->is_red = true;
                Rr(x->parent);
                w = x->parent->left;
            }

            if (!w->right->is_red && !w->left->is_red) {
                w->is_red = true;
                x = x->parent;
            } else {
                if (!w->left->is_red) {
                    w->right->is_red = false;
                    w->is_red = true;
                    Lr(w);
                    w = x->parent->left;
                }

                w->is_red = x->parent->is_red;
                x->parent->is_red = false;
                w->left->is_red = false;
                Rr(x->parent);
                x = root;
            }
        }
    }

    x->is_red = false;
}

// снимок
snapshotNode* rbTree::snapshot() const {
    struct Builder {
        static snapshotNode* build(rbNode* p, rbNode* nil) {
            if (p == nil) return nullptr;
            snapshotNode* s = new snapshotNode();
            s->keys.push_back(p->key);
            s->is_red = p->is_red;
            s->children.push_back(build(p->left, nil));
            s->children.push_back(build(p->right, nil));
            return s;
        }
    };
    return Builder::build(root, nil);
}
