#pragma once

#include <random>
#include <utility>
#include <string>

int getImplicitPriority();

struct implicitNode {
    int size;
    int key;
    int priority;
    implicitNode* left, *right;
    explicit implicitNode(int key_) : key(key_), size(1),
    priority(getImplicitPriority()),
    left(nullptr), right(nullptr) {}
};

struct snapshotNode;

class implicitTreap {
 public:
     implicitTreap();
     ~implicitTreap();

     int get(int pos);
     int indexOf(int value);
     void insert(int pos, int value);
     void erase(int pos);
     snapshotNode* snapshot() const;

     bool empty() const;
     implicitNode* split_off(int k);
     implicitNode* release_root();
     void adopt_root(implicitNode* r);
     static implicitNode* merge(implicitNode* lhs, implicitNode* rhs);
     static std::pair<implicitNode*, implicitNode*>
         split(implicitNode* start, int k);

 private:
     implicitNode* root;

     void clear(implicitNode* start);
     implicitNode* getimplicitNode(implicitNode* start, int pos);

     static void update(implicitNode *p);
     static int size(implicitNode* p);
};

