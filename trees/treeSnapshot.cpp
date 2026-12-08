#include "treeSnapshot.h"

snapshotNode::~snapshotNode() {
    for (snapshotNode* child : children) {
        delete child;
    }
}