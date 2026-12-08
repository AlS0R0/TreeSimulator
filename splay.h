#pragma once


struct splayNode {
    int key;
    splayNode* left, *right;
    explicit splayNode(int key_) : key(key_),
    left(nullptr), right(nullptr) {}
};

struct snapshotNode;

class SplayTree {
 public:
     SplayTree();
     ~SplayTree();

     bool exist(int value);
     void insert(int value);
     void erase(int value);
     snapshotNode* snapshot() const;

 private:
     splayNode* root;

     void clear(splayNode* start);
     static splayNode* splay(splayNode* start, int k);

     static splayNode* zig(splayNode* p);
     static splayNode* zag(splayNode* p);

     /*
     static Node* zigzig(Node* p);
     static Node* zagzag(Node* p);
     static Node* zigzag(Node* p);
     static Node* zagzig(Node* p);
     */
};

