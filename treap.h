#pragma once

#include <random>
#include <utility>
#include <string>

struct Node {
    int key;
    int priority;
    Node* left, *right;
    explicit Node(int key_) : key(key_), priority(getPriority()),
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
     Node* root;

     void clear(Node* start);
     Node* merge(Node* lhs, Node* rhs);
     std::pair<Node*, Node*> split(Node* root, int value);
     bool find(Node* start, int value);
};

