#include "core/SplayTree.h"

void SplayTree::clear() {
    root_ = nullptr;
    nodes_.clear();
}

void SplayTree::insert(unsigned char key, const std::string& value) {
    if (root_ == nullptr) {
        root_ = createNode(key, value, nullptr);
        return;
    }

    Node* current = root_;
    Node* parent = nullptr;

    while (current != nullptr) {
        parent = current;

        if (key == current->key) {
            current->value = value;
            splay(current);
            return;
        }

        current = (key < current->key) ? current->left : current->right;
    }

    Node* inserted = createNode(key, value, parent);
    if (key < parent->key) {
        parent->left = inserted;
    } else {
        parent->right = inserted;
    }

    splay(inserted);
}

std::string SplayTree::search(unsigned char key) {
    Node* node = findNode(key);
    if (node == nullptr) {
        return "";
    }

    return node->value;
}

bool SplayTree::contains(unsigned char key) {
    return !search(key).empty();
}

bool SplayTree::isEmpty() const {
    return root_ == nullptr;
}

unsigned char SplayTree::rootKey() const {
    return root_ == nullptr ? 0 : root_->key;
}

SplayTree::Node* SplayTree::findNode(unsigned char key) {
    Node* current = root_;
    Node* lastVisited = nullptr;

    while (current != nullptr) {
        lastVisited = current;
        if (key == current->key) {
            splay(current);
            return current;
        }

        current = (key < current->key) ? current->left : current->right;
    }

    if (lastVisited != nullptr) {
        splay(lastVisited);
    }

    return nullptr;
}

SplayTree::Node* SplayTree::createNode(unsigned char key, const std::string& value, Node* parent) {
    nodes_.push_back(std::make_unique<Node>(Node{key, value, nullptr, nullptr, parent}));
    return nodes_.back().get();
}

void SplayTree::splay(Node* node) {
    while (node != nullptr && node->parent != nullptr) {
        Node* parent = node->parent;
        Node* grandparent = parent->parent;

        if (grandparent == nullptr) {
            if (node == parent->left) {
                rotateRight(parent);
            } else {
                rotateLeft(parent);
            }
            continue;
        }

        const bool nodeIsLeft = (node == parent->left);
        const bool parentIsLeft = (parent == grandparent->left);

        if (nodeIsLeft && parentIsLeft) {
            rotateRight(grandparent);
            rotateRight(parent);
        } else if (!nodeIsLeft && !parentIsLeft) {
            rotateLeft(grandparent);
            rotateLeft(parent);
        } else if (nodeIsLeft && !parentIsLeft) {
            rotateRight(parent);
            rotateLeft(grandparent);
        } else {
            rotateLeft(parent);
            rotateRight(grandparent);
        }
    }

    root_ = node;
}

void SplayTree::rotateLeft(Node* node) {
    Node* pivot = node->right;
    if (pivot == nullptr) {
        return;
    }

    node->right = pivot->left;
    if (pivot->left != nullptr) {
        pivot->left->parent = node;
    }

    pivot->parent = node->parent;

    if (node->parent == nullptr) {
        root_ = pivot;
    } else if (node == node->parent->left) {
        node->parent->left = pivot;
    } else {
        node->parent->right = pivot;
    }

    pivot->left = node;
    node->parent = pivot;
}

void SplayTree::rotateRight(Node* node) {
    Node* pivot = node->left;
    if (pivot == nullptr) {
        return;
    }

    node->left = pivot->right;
    if (pivot->right != nullptr) {
        pivot->right->parent = node;
    }

    pivot->parent = node->parent;

    if (node->parent == nullptr) {
        root_ = pivot;
    } else if (node == node->parent->left) {
        node->parent->left = pivot;
    } else {
        node->parent->right = pivot;
    }

    pivot->right = node;
    node->parent = pivot;
}

