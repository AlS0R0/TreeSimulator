#include "rbTree.h"

//конструктор и деструктор

rbTree::rbTree() : root(nullptr) {}

rbTree::~rbTree() {
    clear(root);
}
