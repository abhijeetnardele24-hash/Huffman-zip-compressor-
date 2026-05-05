#include "core/MinHeap.h"

#include <stdexcept>

bool MinHeap::comesBefore(const HuffNode* lhs, const HuffNode* rhs) {
    if (lhs->frequency != rhs->frequency) {
        return lhs->frequency < rhs->frequency;
    }

    return lhs->nodeId < rhs->nodeId;
}

void MinHeap::insert(HuffNode* node) {
    heap_.push_back(node);
    heapifyUp(static_cast<int>(heap_.size()) - 1);
}

HuffNode* MinHeap::extractMin() {
    if (heap_.empty()) {
        throw std::runtime_error("MinHeap::extractMin called on empty heap");
    }

    HuffNode* minNode = heap_.front();
    heap_.front() = heap_.back();
    heap_.pop_back();

    if (!heap_.empty()) {
        heapifyDown(0);
    }

    return minNode;
}

bool MinHeap::isEmpty() const {
    return heap_.empty();
}

int MinHeap::size() const {
    return static_cast<int>(heap_.size());
}

void MinHeap::heapifyUp(int index) {
    while (index > 0) {
        const int parentIndex = (index - 1) / 2;
        if (!comesBefore(heap_[index], heap_[parentIndex])) {
            break;
        }

        swapNodes(index, parentIndex);
        index = parentIndex;
    }
}

void MinHeap::heapifyDown(int index) {
    while (true) {
        const int leftIndex = (2 * index) + 1;
        const int rightIndex = (2 * index) + 2;
        int smallest = index;

        if (leftIndex < size() && comesBefore(heap_[leftIndex], heap_[smallest])) {
            smallest = leftIndex;
        }

        if (rightIndex < size() && comesBefore(heap_[rightIndex], heap_[smallest])) {
            smallest = rightIndex;
        }

        if (smallest == index) {
            break;
        }

        swapNodes(index, smallest);
        index = smallest;
    }
}

void MinHeap::swapNodes(int leftIndex, int rightIndex) {
    HuffNode* temp = heap_[leftIndex];
    heap_[leftIndex] = heap_[rightIndex];
    heap_[rightIndex] = temp;
}

