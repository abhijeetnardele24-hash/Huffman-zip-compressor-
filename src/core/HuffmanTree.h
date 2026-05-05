#pragma once

#include <array>
#include <memory>
#include <string>
#include <vector>

#include "core/HuffNode.h"

class HuffmanTree {
public:
    void build(const std::array<int, 256>& frequencies);
    std::string decode(const std::string& bits) const;

    HuffNode* getRoot() const;
    const std::vector<MergeStep>& getSteps() const;
    const std::array<std::string, 256>& getCodes() const;
    std::string getCodeFor(unsigned char character) const;
    bool empty() const;

private:
    HuffNode* root_ = nullptr;
    int nextNodeId_ = 0;
    std::vector<std::unique_ptr<HuffNode>> nodes_;
    std::vector<MergeStep> steps_;
    std::array<std::string, 256> codes_{};

    HuffNode* makeNode(unsigned char character, int frequency, HuffNode* left, HuffNode* right, int stepNumber);
    void generateCodes(HuffNode* node, const std::string& prefix);
    void clear();
};

