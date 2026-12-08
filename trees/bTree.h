#pragma once

#include <vector>

struct bNode {
    std::vector<int> keys;
    std::vector<bNode*> children;
    bool leaf;
    explicit bNode(bool leaf_) : leaf(leaf_) {}
};

struct snapshotNode;

class bTree {
 public:
     bTree();
     ~bTree();

     bool exist(int value);
     void insert(int value);
     void erase(int value);
     snapshotNode* snapshot() const;

 private:
     static constexpr int kT = 3;
     bNode* root;

     void clear(bNode* start);
     bool find(bNode* start, int value);
     void splitChild(bNode* p, int i);
     void insertNonFull(bNode* p, int value);
     void erase(bNode* p, int value);
     void eraseFromLeaf(bNode* p, int idx);
     void eraseFromNonLeaf(bNode* p, int idx);
     int predecessor(bNode* p, int idx);
     int successor(bNode* p, int idx);
     void fill(bNode* p, int idx);
     void borrowFromPrev(bNode* p, int idx);
     void borrowFromNext(bNode* p, int idx);
     void merge(bNode* p, int idx);
};