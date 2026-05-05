#include "core/HuffmanTree.h"

#include <stdexcept>

#include "core/MinHeap.h"

void HuffmanTree::build(const std::array<int, 256>& frequencies) {
    clear();

    MinHeap heap;
    for (int index = 0; index < static_cast<int>(frequencies.size()); ++index) {
        if (frequencies[index] > 0) {
            heap.insert(makeNode(static_cast<unsigned char>(index), frequencies[index], nullptr, nullptr, 0));
        }
    }

    if (heap.isEmpty()) {
        return;
    }

    if (heap.size() == 1) {
        root_ = heap.extractMin();
        codes_[root_->character] = "0";
        return;
    }

    int stepNumber = 1;
    while (heap.size() > 1) {
        HuffNode* left = heap.extractMin();
        HuffNode* right = heap.extractMin();
        HuffNode* merged = makeNode(0, left->frequency + right->frequency, left, right, stepNumber);

        steps_.push_back(MergeStep{left, right, merged, stepNumber});
        heap.insert(merged);
        ++stepNumber;
    }

    root_ = heap.extractMin();
    generateCodes(root_, "");
}

std::string HuffmanTree::decode(const std::string& bits) const {
    if (root_ == nullptr) {
        return "";
    }

    if (root_->isLeaf()) {
        return std::string(bits.size(), static_cast<char>(root_->character));
    }

    std::string decoded;
    decoded.reserve(bits.size());

    HuffNode* current = root_;
    for (char bit : bits) {
        if (bit == '0') {
            current = current->left;
        } else if (bit == '1') {
            current = current->right;
        } else {
            throw std::runtime_error("Encoded bitstream contains non-binary character");
        }

        if (current == nullptr) {
            throw std::runtime_error("Encoded bitstream does not match the Huffman tree");
        }

        if (current->isLeaf()) {
            decoded.push_back(static_cast<char>(current->character));
            current = root_;
        }
    }

    if (current != root_) {
        throw std::runtime_error("Encoded bitstream ended mid-symbol");
    }

    return decoded;
}

HuffNode* HuffmanTree::getRoot() const {
    return root_;
}

const std::vector<MergeStep>& HuffmanTree::getSteps() const {
    return steps_;
}

const std::array<std::string, 256>& HuffmanTree::getCodes() const {
    return codes_;
}

std::string HuffmanTree::getCodeFor(unsigned char character) const {
    return codes_[character];
}

bool HuffmanTree::empty() const {
    return root_ == nullptr;
}

HuffNode* HuffmanTree::makeNode(unsigned char character, int frequency, HuffNode* left, HuffNode* right, int stepNumber) {
    nodes_.push_back(std::make_unique<HuffNode>(HuffNode{
        character,
        frequency,
        left,
        right,
        stepNumber,
        nextNodeId_++
    }));

    return nodes_.back().get();
}

void HuffmanTree::generateCodes(HuffNode* node, const std::string& prefix) {
    if (node == nullptr) {
        return;
    }

    if (node->isLeaf()) {
        codes_[node->character] = prefix.empty() ? "0" : prefix;
        return;
    }

    generateCodes(node->left, prefix + "0");
    generateCodes(node->right, prefix + "1");
}

void HuffmanTree::clear() {
    root_ = nullptr;
    nextNodeId_ = 0;
    nodes_.clear();
    steps_.clear();
    codes_.fill("");
}

