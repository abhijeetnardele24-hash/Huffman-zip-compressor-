#pragma once

#include <array>
#include <string>
#include <vector>

class CodeTrie {
public:
    void clear();
    bool insert(const std::string& code);
    bool isPrefixFree() const;

private:
    struct Node {
        std::array<int, 2> child{{-1, -1}};
        bool terminal = false;
    };

    bool prefixFree_ = true;
    std::vector<Node> nodes_{{Node{}}};
};
