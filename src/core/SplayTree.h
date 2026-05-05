#pragma once

#include <memory>
#include <string>
#include <vector>

class SplayTree {
public:
    struct Node {
        unsigned char key;
        std::string value;
        Node* left;
        Node* right;
        Node* parent;
    };

    SplayTree() = default;

    void clear();
    void insert(unsigned char key, const std::string& value);
    std::string search(unsigned char key);
    bool contains(unsigned char key);
    bool isEmpty() const;
    unsigned char rootKey() const;

private:
    Node* root_ = nullptr;
    std::vector<std::unique_ptr<Node>> nodes_;

    Node* findNode(unsigned char key);
    Node* createNode(unsigned char key, const std::string& value, Node* parent);
    void splay(Node* node);
    void rotateLeft(Node* node);
    void rotateRight(Node* node);
};

