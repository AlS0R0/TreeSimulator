#include "tree_layout.h"

#include "treeSnapshot.h"

#include <algorithm>

namespace {

constexpr double kSlotWidth = 60.0;
constexpr double kLevelHeight = kSlotWidth * 1.5;
constexpr double kKeyCellWidth = 48.0;

struct LayoutBuilder {
    treeLayout result;
    int next_slot = 0;
    int max_depth = 0;

    int visit(const snapshotNode* node, int depth) {
        if (!node) return -1;
        max_depth = std::max(max_depth, depth);

        layoutNode out;
        out.keys = node->keys;
        out.is_red = node->is_red;
        out.is_rect = node->is_bnode;
        out.depth = depth;
        out.y = depth;

        if (!out.is_rect) {
            int left = visit(node->children[0], depth + 1);
            out.x = next_slot++ * kSlotWidth;
            int right = visit(node->children[1], depth + 1);
            out.width = kNodeRadius * 2;

            if (left >= 0) {
                out.children.push_back(left);
                out.anchors.push_back(out.x);
            }
            if (right >= 0) {
                out.children.push_back(right);
                out.anchors.push_back(out.x);
            }
        } else {
            size_t count = node->keys.size();
            std::vector<double> key_x;
            std::vector<int> child_at(node->children.size(), -1);

            for (size_t i = 0; i < count; ++i) {
                if (i < node->children.size()) {
                    child_at[i] = visit(node->children[i], depth + 1);
                }
                key_x.push_back(next_slot++ * kSlotWidth);
            }
            if (node->children.size() > count) {
                child_at[count] = visit(node->children.back(), depth + 1);
            }

            out.x = (key_x.front() + key_x.back()) / 2;
            out.width = (count - 1) * kSlotWidth + kKeyCellWidth;

            double cell = out.width / count;
            for (size_t i = 0; i < child_at.size(); ++i) {
                if (child_at[i] < 0) continue;
                out.children.push_back(child_at[i]);
                double anchor;
                if (i == 0) {
                    anchor = out.x - out.width / 2;
                } else if (i == count) {
                    anchor = out.x + out.width / 2;
                } else {
                    anchor = out.x - out.width / 2 + cell * i;
                }
                out.anchors.push_back(anchor);
            }
        }

        result.nodes.push_back(out);
        return static_cast<int>(result.nodes.size()) - 1;
    }
};

}

treeLayout build_layout(const snapshotNode* root) {
    LayoutBuilder builder;
    builder.visit(root, 0);

    int levels = builder.max_depth + 1;
    double span = builder.next_slot * kSlotWidth;
    double level = kLevelHeight;
    if (levels > 1) {
        level = std::max(level, std::min(280.0, span / levels * 0.9));
    }
    for (layoutNode& node : builder.result.nodes) {
        node.y *= level;
    }

    builder.result.width = span;
    builder.result.height = levels * level;
    return builder.result;
}