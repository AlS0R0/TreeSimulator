#pragma once

#include <random>
#include <utility>
#include <string>

int getPriority();

struct treapNode {
    int key;
    int priority;
    treapNode* left, *right;
    explicit treapNode(int key_) : key(key_), priority(getPriority()),
    left(nullptr), right(nullptr) {}
};

struct snapshotNode;

class Treap {
 public:
     Treap();
     ~Treap();

     bool exist(int value);
     void insert(int value);
     void erase(int value);
     snapshotNode* snapshot() const;

     bool empty() const;
     treapNode* split_off(int value);
     treapNode* release_root();
     void adopt_root(treapNode* r);
     static treapNode* merge(treapNode* lhs, treapNode* rhs);

 private:
     treapNode* root;

     void clear(treapNode* start);
     std::pair<treapNode*, treapNode*> split(treapNode* root, int value);
     bool find(treapNode* start, int value);
};

