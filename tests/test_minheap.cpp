#include <stdexcept>

#include <gtest/gtest.h>

#include "core/MinHeap.h"

namespace {

HuffNode makeNode(unsigned char character, int frequency, int nodeId) {
    return HuffNode{character, frequency, nullptr, nullptr, 0, nodeId};
}

}  // namespace

TEST(MinHeapTest, ExtractsNodesInAscendingFrequencyOrder) {
    HuffNode a = makeNode('a', 7, 0);
    HuffNode b = makeNode('b', 2, 1);
    HuffNode c = makeNode('c', 4, 2);

    MinHeap heap;
    heap.insert(&a);
    heap.insert(&b);
    heap.insert(&c);

    EXPECT_EQ(heap.extractMin()->character, 'b');
    EXPECT_EQ(heap.extractMin()->character, 'c');
    EXPECT_EQ(heap.extractMin()->character, 'a');
}

TEST(MinHeapTest, TieBreaksByNodeIdForDeterministicOrdering) {
    HuffNode a = makeNode('a', 3, 10);
    HuffNode b = makeNode('b', 3, 4);
    HuffNode c = makeNode('c', 3, 7);

    MinHeap heap;
    heap.insert(&a);
    heap.insert(&b);
    heap.insert(&c);

    EXPECT_EQ(heap.extractMin()->character, 'b');
    EXPECT_EQ(heap.extractMin()->character, 'c');
    EXPECT_EQ(heap.extractMin()->character, 'a');
}

TEST(MinHeapTest, ExtractMinThrowsOnEmptyHeap) {
    MinHeap heap;
    EXPECT_THROW(heap.extractMin(), std::runtime_error);
}
