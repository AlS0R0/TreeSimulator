#include "btree.h"

#include <iostream>

// конструктор и деструктор
BTree::BTree(int order_) : root(nullptr), order(order_) {
    maxKeys = order - 1;
    minKeys = order / 2 - 1;
}

BTree::~BTree() {
    clear(root);
}

// операции в дереве
bool BTree::exist(int value) {
    BNode* current = root;

    while (current) {
        int i = find_key_index(current, value);
        if (i < current->keyCount && current->keys[i] == value) return true;
        if (current->isLeaf) return false;
        current = current->children[i];
    }

    return false;
}

void BTree::insert(int value) {
    if (!root) {
        root = new BNode(order, true);
        root->keys[0] = value;
        root->keyCount = 1;
        return;
    }

    if (root->keyCount == maxKeys) {
        BNode* new_root = new BNode(order, false);
        new_root->children[0] = root;
        split_child(new_root, 0);
        root = new_root;
    }

    insert_non_full(root, value);
}

void BTree::erase(int value) {
    if (!root) return;

    erase_from(root, value);

    if (root->keyCount == 0) {
        BNode* old = root;
        root = root->isLeaf ? nullptr : root->children[0];
        delete[] old->keys;
        delete[] old->children;
        delete old;
    }
}

// вспомогательные функции
void BTree::clear(BNode* start) {
    if (!start) return;
    if (!start->isLeaf) {
        for (int i = 0; i <= start->keyCount; ++i) clear(start->children[i]);
    }
    delete[] start->keys;
    delete[] start->children;
    delete start;
    return;
}

/*
void BTree::print() {
    print_node(root, 0);
}
*/

/*
void BTree::print_node(BNode* start, int level) {
    if (!start) return;

    for (int i = 0; i < level; ++i) std::cout << "  ";
    std::cout << "[";
    for (int i = 0; i < start->keyCount; ++i) {
        if (i > 0) std::cout << " ";
        std::cout << start->keys[i];
    }
    std::cout << "]" << (start->isLeaf ? " (leaf)" : "") << "\n";

    if (!start->isLeaf) {
        for (int i = 0; i <= start->keyCount; ++i)
            print_node(start->children[i], level + 1);
    }
}
*/

int BTree::find_key_index(BNode* node, int value) {
    int i = 0;
    while (i < node->keyCount && node->keys[i] < value) ++i;
    return i;
}

int BTree::get_predecessor(BNode* node) {
    while (!node->isLeaf) node = node->children[node->keyCount];
    return node->keys[node->keyCount - 1];
}

int BTree::get_successor(BNode* node) {
    while (!node->isLeaf) node = node->children[0];
    return node->keys[0];
}

// вставка
void BTree::split_child(BNode* parent, int index) {
    BNode* node = parent->children[index];
    BNode* right = new BNode(order, node->isLeaf);

    int mid = order / 2 - 1;
    int middle = node->keys[mid];

    right->keyCount = maxKeys - mid - 1;
    for (int i = 0; i < right->keyCount; ++i)
        right->keys[i] = node->keys[mid + 1 + i];

    if (!node->isLeaf) {
        for (int i = 0; i <= right->keyCount; ++i)
            right->children[i] = node->children[mid + 1 + i];
    }

    node->keyCount = mid;

    for (int i = parent->keyCount; i > index; --i)
        parent->keys[i] = parent->keys[i - 1];
    for (int i = parent->keyCount + 1; i > index + 1; --i)
        parent->children[i] = parent->children[i - 1];

    parent->keys[index] = middle;
    parent->children[index + 1] = right;
    parent->keyCount++;
}

void BTree::insert_non_full(BNode* node, int value) {
    int i = find_key_index(node, value);

    if (node->isLeaf) {
        for (int j = node->keyCount; j > i; --j)
            node->keys[j] = node->keys[j - 1];
        node->keys[i] = value;
        node->keyCount++;
        return;
    }

    if (node->children[i]->keyCount == maxKeys) {
        split_child(node, i);
        if (value > node->keys[i]) i++;
    }

    insert_non_full(node->children[i], value);
}

// удаление
void BTree::erase_from(BNode* node, int value) {
    int i = find_key_index(node, value);
    bool found = (i < node->keyCount && node->keys[i] == value);

    if (found) {
        if (node->isLeaf) {
            for (int j = i; j < node->keyCount - 1; ++j)
                node->keys[j] = node->keys[j + 1];
            node->keyCount--;
        } else {
            if (node->children[i]->keyCount > minKeys) {
                int pred = get_predecessor(node->children[i]);
                node->keys[i] = pred;
                erase_from(node->children[i], pred);
            } else if (node->children[i + 1]->keyCount > minKeys) {
                int succ = get_successor(node->children[i + 1]);
                node->keys[i] = succ;
                erase_from(node->children[i + 1], succ);
            } else {
                merge_children(node, i);
                erase_from(node->children[i], value);
            }
        }
        return;
    }

    if (node->isLeaf) return;

    if (node->children[i]->keyCount == minKeys) {
        if (i > 0 && node->children[i - 1]->keyCount > minKeys) {
            borrow_from_left(node, i);
        } else if (i < node->keyCount && node->children[i + 1]->keyCount > minKeys) {
            borrow_from_right(node, i);
        } else {
            if (i < node->keyCount) {
                merge_children(node, i);
            } else {
                merge_children(node, i - 1);
                i--;
            }
        }
    }

    erase_from(node->children[i], value);
}

void BTree::borrow_from_left(BNode* parent, int index) {
    BNode* child = parent->children[index];
    BNode* left = parent->children[index - 1];

    for (int i = child->keyCount; i > 0; --i)
        child->keys[i] = child->keys[i - 1];

    if (!child->isLeaf) {
        for (int i = child->keyCount + 1; i > 0; --i)
            child->children[i] = child->children[i - 1];
        child->children[0] = left->children[left->keyCount];
    }

    child->keys[0] = parent->keys[index - 1];
    parent->keys[index - 1] = left->keys[left->keyCount - 1];

    left->keyCount--;
    child->keyCount++;
}

void BTree::borrow_from_right(BNode* parent, int index) {
    BNode* child = parent->children[index];
    BNode* right = parent->children[index + 1];

    child->keys[child->keyCount] = parent->keys[index];
    if (!child->isLeaf)
        child->children[child->keyCount + 1] = right->children[0];

    parent->keys[index] = right->keys[0];

    for (int i = 0; i < right->keyCount - 1; ++i)
        right->keys[i] = right->keys[i + 1];
    if (!right->isLeaf) {
        for (int i = 0; i < right->keyCount; ++i)
            right->children[i] = right->children[i + 1];
    }

    child->keyCount++;
    right->keyCount--;
}

void BTree::merge_children(BNode* parent, int index) {
    BNode* left = parent->children[index];
    BNode* right = parent->children[index + 1];

    left->keys[left->keyCount] = parent->keys[index];
    for (int i = 0; i < right->keyCount; ++i)
        left->keys[left->keyCount + 1 + i] = right->keys[i];

    if (!left->isLeaf) {
        for (int i = 0; i <= right->keyCount; ++i) {
            left->children[left->keyCount + 1 + i] = right->children[i];
            right->children[i] = nullptr;
        }
    }

    left->keyCount += 1 + right->keyCount;

    for (int i = index; i < parent->keyCount - 1; ++i)
        parent->keys[i] = parent->keys[i + 1];
    for (int i = index + 1; i < parent->keyCount; ++i)
        parent->children[i] = parent->children[i + 1];
    parent->keyCount--;

    delete[] right->keys;
    delete[] right->children;
    delete right;
}
