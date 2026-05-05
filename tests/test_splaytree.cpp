#include <gtest/gtest.h>

#include "core/SplayTree.h"

TEST(SplayTreeTest, InsertAndSearchReturnsStoredValue) {
    SplayTree tree;
    tree.insert('a', "00");
    tree.insert('b', "01");
    tree.insert('c', "10");

    EXPECT_EQ(tree.search('b'), "01");
    EXPECT_EQ(tree.rootKey(), 'b');
}

TEST(SplayTreeTest, RepeatedSearchKeepsHotKeyAtRoot) {
    SplayTree tree;
    for (unsigned char key = 'a'; key <= 'z'; ++key) {
        tree.insert(key, std::string(1, static_cast<char>(key)));
    }

    for (int index = 0; index < 10; ++index) {
        EXPECT_EQ(tree.search('m'), "m");
    }

    EXPECT_EQ(tree.rootKey(), 'm');
}

TEST(SplayTreeTest, MissingSearchReturnsEmptyString) {
    SplayTree tree;
    tree.insert('a', "0");

    EXPECT_EQ(tree.search('z'), "");
    EXPECT_FALSE(tree.isEmpty());
}

