#pragma once

#include <vector>

struct snapshotNode;

constexpr double kNodeRadius = 24.0;
constexpr double kRectHeight = 40.0;

struct layoutNode {
    std::vector<int> keys;
    bool is_red = false;
    bool is_rect = false;
    int depth = 0;
    double x = 0;
    double y = 0;
    double width = 0;
    std::vector<int> children;
    std::vector<double> anchors;
};

struct treeLayout {
    std::vector<layoutNode> nodes;
    double width = 0;
    double height = 0;
};

treeLayout build_layout(const snapshotNode* root);