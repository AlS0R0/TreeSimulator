#pragma once

#include <string>

struct Node {
    int key, height;
    Node* left, *right;
    explicit Node(int key_) : key(key_), height(0),
    left(nullptr), right(nullptr) {}
};

struct snapshotNode;

class avlTree {
 public:
     avlTree();
     ~avlTree();

     bool exist(int value);
     void insert(int value);
     void erase(int value);
     snapshotNode* snapshot() const;

 private:
     Node* root;

     void clear(Node* start);
     bool find(Node* start, int value);
     Node* insert(Node* p, int value);
     Node* erase(Node* p, int value);
     Node* next(Node* p);

     static int height(Node* p);
     static int diff(Node* p);
     static Node* balance(Node* p);
     static void fix(Node* p);

     static Node* Lr(Node* p);
     static Node* Rr(Node* p);
     static Node* LRr(Node* p);
     static Node* RLr(Node* p);
};

