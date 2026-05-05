#include "core/CodeTrie.h"

#include <stdexcept>

void CodeTrie::clear() {
    nodes_.clear();
    nodes_.push_back(Node{});
    prefixFree_ = true;
}

bool CodeTrie::insert(const std::string& code) {
    if (code.empty()) {
        prefixFree_ = false;
        return false;
    }

    int current = 0;
    for (std::size_t index = 0; index < code.size(); ++index) {
        const char bit = code[index];
        const int branch = bit == '0' ? 0 : (bit == '1' ? 1 : -1);
        if (branch < 0) {
            throw std::runtime_error("CodeTrie received non-binary code");
        }

        if (nodes_[current].terminal) {
            prefixFree_ = false;
            return false;
        }

        if (nodes_[current].child[branch] == -1) {
            nodes_[current].child[branch] = static_cast<int>(nodes_.size());
            nodes_.push_back(Node{});
        }
        current = nodes_[current].child[branch];

        if (index == code.size() - 1) {
            if (nodes_[current].terminal) {
                prefixFree_ = false;
                return false;
            }
            if (nodes_[current].child[0] != -1 || nodes_[current].child[1] != -1) {
                prefixFree_ = false;
                return false;
            }
            nodes_[current].terminal = true;
        }
    }

    return true;
}

bool CodeTrie::isPrefixFree() const {
    return prefixFree_;
}
