#pragma once

struct HuffNode {
    unsigned char character;
    int frequency;
    HuffNode* left;
    HuffNode* right;
    int stepNumber;
    int nodeId;

    bool isLeaf() const {
        return left == nullptr && right == nullptr;
    }
};

struct MergeStep {
    HuffNode* left;
    HuffNode* right;
    HuffNode* result;
    int stepNumber;
};

