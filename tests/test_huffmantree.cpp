#include <array>
#include <string>

#include <gtest/gtest.h>

#include "core/HuffmanTree.h"

namespace {

std::string encodeWithCodes(const std::string& text, const HuffmanTree& tree) {
    std::string encoded;
    for (unsigned char character : text) {
        encoded += tree.getCodeFor(character);
    }
    return encoded;
}

}  // namespace

TEST(HuffmanTreeTest, HandlesSingleCharacterInput) {
    std::array<int, 256> frequencies{};
    frequencies[static_cast<unsigned char>('x')] = 9;

    HuffmanTree tree;
    tree.build(frequencies);

    EXPECT_FALSE(tree.empty());
    EXPECT_EQ(tree.getCodeFor('x'), "0");
    EXPECT_EQ(tree.getSteps().size(), 0u);
    EXPECT_EQ(tree.decode("0000"), "xxxx");
}

TEST(HuffmanTreeTest, RoundTripsKnownText) {
    const std::string text = "aabbbccccdddd";

    std::array<int, 256> frequencies{};
    for (unsigned char character : text) {
        ++frequencies[character];
    }

    HuffmanTree tree;
    tree.build(frequencies);

    const std::string encoded = encodeWithCodes(text, tree);
    EXPECT_EQ(tree.decode(encoded), text);
    EXPECT_EQ(tree.getSteps().size(), 3u);
}

TEST(HuffmanTreeTest, EmptyFrequencyTableProducesEmptyTree) {
    std::array<int, 256> frequencies{};

    HuffmanTree tree;
    tree.build(frequencies);

    EXPECT_TRUE(tree.empty());
    EXPECT_EQ(tree.getRoot(), nullptr);
    EXPECT_TRUE(tree.decode("").empty());
}

