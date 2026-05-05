#include <gtest/gtest.h>

#include "core/CodeTrie.h"

TEST(CodeTrieTest, AcceptsPrefixFreeCodes) {
    CodeTrie trie;
    trie.clear();

    EXPECT_TRUE(trie.insert("0"));
    EXPECT_TRUE(trie.insert("10"));
    EXPECT_TRUE(trie.insert("110"));
    EXPECT_TRUE(trie.insert("111"));
    EXPECT_TRUE(trie.isPrefixFree());
}

TEST(CodeTrieTest, RejectsNonPrefixFreeCodes) {
    CodeTrie trie;
    trie.clear();

    EXPECT_TRUE(trie.insert("0"));
    EXPECT_FALSE(trie.insert("01"));
    EXPECT_FALSE(trie.isPrefixFree());
}
