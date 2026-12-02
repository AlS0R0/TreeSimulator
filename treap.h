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

class Treap {
 public:
     Treap();
     ~Treap();

     bool exist(int value);
     void insert(int value);
     void erase(int value);

 private:
     treapNode* root;

     void clear(treapNode* start);
     treapNode* merge(treapNode* lhs, treapNode* rhs);
     std::pair<treapNode*, treapNode*> split(treapNode* root, int value);
     bool find(treapNode* start, int value);
};

