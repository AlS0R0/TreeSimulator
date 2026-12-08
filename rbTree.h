#pragma once

struct rbNode {
    int key;
    bool is_red;
    rbNode* parent, *left, *right;
    explicit rbNode(int key_) : key(key_), is_red(true),
    parent(nullptr), left(nullptr), right(nullptr) {}
};

class rbTree {
 public:
     rbTree();
     ~rbTree();

     bool exist(int value);
     void insert(int value);
     void erase(int value);

 private:
     rbNode* root;
     rbNode* nil;

     void clear(rbNode* start);
     rbNode* find(int value);
     rbNode* minimum(rbNode* start);

     void transplant(rbNode* u, rbNode* v);
     void Lr(rbNode* p);
     void Rr(rbNode* p);
     void insertFixup(rbNode* p);
     void eraseFixup(rbNode* p);
};
