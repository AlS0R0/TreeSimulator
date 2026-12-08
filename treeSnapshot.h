#pragma once

#include <vector>

struct snapshotNode {
    std::vector<int> keys;
    bool is_red = false;
    bool is_bnode = false;
    std::vector<snapshotNode*> children;

    snapshotNode() = default;
    ~snapshotNode();

    snapshotNode(const snapshotNode&) = delete;
    snapshotNode& operator=(const snapshotNode&) = delete;
};