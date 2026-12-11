#pragma once

template <typename T>
struct AVLNode {
    T value;
    AVLNode* left = nullptr;
    AVLNode* right = nullptr;
    int height = 1;
    bool rightThread = false;

    explicit AVLNode(const T& value) : value(value) {}
};
