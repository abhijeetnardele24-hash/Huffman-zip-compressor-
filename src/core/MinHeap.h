#pragma once

#include <vector>

#include "core/HuffNode.h"

class MinHeap {
public:
    void insert(HuffNode* node);
    HuffNode* extractMin();
    bool isEmpty() const;
    int size() const;

private:
    std::vector<HuffNode*> heap_;

    static bool comesBefore(const HuffNode* lhs, const HuffNode* rhs);
    void heapifyUp(int index);
    void heapifyDown(int index);
    void swapNodes(int leftIndex, int rightIndex);
};

