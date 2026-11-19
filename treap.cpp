#include <iostream>
#include <random>
#include <utility>
#include <string>

int getPriority() {
    static std::mt19937 rng(42);
    static std::uniform_int_distribution<int> dist(1, 1000000);

    return dist(rng);
}

struct Node {
    int key;
    int priority;
    Node* left, *right;
    explicit Node(int key_) : key(key_), priority(getPriority()),
    left(nullptr), right(nullptr) {}
};

class Treap {
 public:
     Treap() : root(nullptr) {}

     ~Treap() {
         clear(root);
     }

     bool exist(int value) {
         return find(root, value);
     }

     void insert(int value) {
         auto p = split(root, value);
         root = merge(merge(p.first, new Node(value)), p.second);
     }

     void erase(int value) {
         auto p1 = split(root, value);
         auto p2 = split(p1.second, value + 1);

         clear(p2.first);

         root = merge(p1.first, p2.second);
     }


 private:
     Node* root;

     void clear(Node* start) {
         if (!start) return;
         if (start->left) clear(start->left);
         if (start->right) clear(start->right);

         delete start;
         return;
     }

     Node* merge(Node* lhs, Node* rhs) {
         if (!lhs || !rhs) {
             return lhs ? lhs : rhs;
         }

         if (lhs->priority > rhs->priority) {
             lhs->right = merge(lhs->right, rhs);
             return lhs;
         } else {
             rhs->left = merge(lhs, rhs->left);
             return rhs;
         }
     }

     std::pair<Node*, Node*> split(Node* root, int value) {
         if (!root) return {nullptr, nullptr};

         if (root->key < value) {
             auto p = split(root->right, value);
             root->right = p.first;
             return {root, p.second};
         } else {
             auto p = split(root->left, value);
             root->left = p.second;
             return {p.first, root};
         }
     }

     bool find(Node* start, int value) {
         if (!start) return false;

         while (start) {
             if (start->key > value) {
                 start = start->left;
             } else if (start->key < value) {
                 start = start->right;
             } else {
                 return true;
             }
         }

         return false;
     }
};

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    Treap tree;

    std::string operation;
    int x;

    while (std::cin >> operation >> x) {
        if (operation == "insert") {
            tree.insert(x);
        } else if (operation == "delete") {
            tree.erase(x);
        } else if (operation == "exists") {
            std::cout << (tree.exist(x) ? "true" : "false") << std::endl;
        }
    }
    return 0;
}
