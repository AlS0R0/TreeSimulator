#pragma once

struct BNode {
    int* keys;
    BNode** children;
    int keyCount;
    bool isLeaf;

    BNode(int order, bool leaf) : keyCount(0), isLeaf(leaf) {
        keys = new int[order - 1];
        children = new BNode*[order];
        for (int i = 0; i < order; ++i) children[i] = nullptr;
    }
};

class BTree {
 public:
     BTree(int order);
     ~BTree();

     bool exist(int value);
     void insert(int value);
     void erase(int value);

     void print();

 private:
     BNode* root;
     int order;
     int maxKeys;
     int minKeys;

     void clear(BNode* start);
     // void print_node(BNode* start, int level);

     int find_key_index(BNode* node, int value);
     int get_predecessor(BNode* node);
     int get_successor(BNode* node);

     void split_child(BNode* parent, int index);
     void insert_non_full(BNode* node, int value);

     void erase_from(BNode* node, int value);
     void borrow_from_left(BNode* parent, int index);
     void borrow_from_right(BNode* parent, int index);
     void merge_children(BNode* parent, int index);
};
