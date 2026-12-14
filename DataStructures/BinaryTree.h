#pragma once
// ============================================================================
//  BinaryTree.h  -  Manually implemented binary trees
//
//  BinaryTree<T>        : general binary tree built explicitly with
//                         setRoot / addLeft / addRight. Used by the GAME as
//                         the puzzle-progression tree (101 -> 102 / 103).
//  BinarySearchTree<T>  : BST built on top of BinaryTree (insert / search keep
//                         the BST ordering). Used by the VISUALIZER.
//
//  Implementation : manually allocated nodes, root pointer, left/right
//                   child pointers, RECURSIVE traversals.
//  Complexity     : BST insert/search O(h)  (O(log n) balanced, O(n) worst)
//                   traversals O(n), clear O(n)
// ============================================================================

#include <cstddef>
#include <utility>

#include "LinkedList.h"

namespace ds {

template <typename T>
class BinaryTree {
public:
    BinaryTree() = default;
    virtual ~BinaryTree() { clear(); }

    BinaryTree(const BinaryTree&) = delete;
    BinaryTree& operator=(const BinaryTree&) = delete;

    // ---- explicit construction (general binary tree) ----------------------
    // Creates the root. Fails if the tree already has a root.
    bool setRoot(const T& value) {
        if (root != nullptr) return false;
        root = new Node(value);
        count = 1;
        return true;
    }

    // Adds `value` as LEFT child of the node holding `parentValue`.
    bool addLeft(const T& parentValue, const T& value) {
        Node* parent = findNode(root, parentValue);
        if (parent == nullptr || parent->left != nullptr) return false;
        parent->left = new Node(value);
        ++count;
        return true;
    }

    // Adds `value` as RIGHT child of the node holding `parentValue`.
    bool addRight(const T& parentValue, const T& value) {
        Node* parent = findNode(root, parentValue);
        if (parent == nullptr || parent->right != nullptr) return false;
        parent->right = new Node(value);
        ++count;
        return true;
    }

    // ---- queries ------------------------------------------------------------
    // Generic O(n) search (works for any binary tree).
    bool contains(const T& value) const { return findNode(root, value) != nullptr; }

    bool isRoot(const T& value) const { return root != nullptr && root->data == value; }

    // Finds the parent of `value`. Returns false if `value` is the root or missing.
    bool parentOf(const T& value, T& parentOut) const {
        const Node* p = findParent(root, value);
        if (p == nullptr) return false;
        parentOut = p->data;
        return true;
    }

    // Children of a node; pointers are nullptr when a child is absent.
    bool childrenOf(const T& value, const T*& leftOut, const T*& rightOut) const {
        const Node* n = findNode(root, value);
        if (n == nullptr) return false;
        leftOut = n->left ? &n->left->data : nullptr;
        rightOut = n->right ? &n->right->data : nullptr;
        return true;
    }

    // ---- recursive traversals ----------------------------------------------
    template <typename Func> void preorder(Func visit) const { preorderRec(root, visit); }
    template <typename Func> void inorder(Func visit) const { inorderRec(root, visit); }
    template <typename Func> void postorder(Func visit) const { postorderRec(root, visit); }

    // Same traversals, collected into a manually implemented LinkedList.
    void preorder(LinkedList<T>& out) const { preorder([&out](const T& v) { out.insertAtEnd(v); }); }
    void inorder(LinkedList<T>& out) const { inorder([&out](const T& v) { out.insertAtEnd(v); }); }
    void postorder(LinkedList<T>& out) const { postorder([&out](const T& v) { out.insertAtEnd(v); }); }

    // Layout helper for drawing: x = in-order position, y = depth.
    // visit(value, depth, x, hasParent, parentDepth, parentX)
    template <typename Func>
    void layout(Func visit) const {
        int x = 0;
        layoutRec(root, 0, x, false, 0, 0, visit);
    }

    int height() const { return heightRec(root); }   // empty tree = 0
    bool isEmpty() const noexcept { return root == nullptr; }
    std::size_t size() const noexcept { return count; }

    void clear() noexcept {
        destroy(root);
        root = nullptr;
        count = 0;
    }

protected:
    struct Node {
        T data;
        Node* left = nullptr;
        Node* right = nullptr;
        explicit Node(const T& d) : data(d) {}
    };

    Node* root = nullptr;
    std::size_t count = 0;

    static void destroy(Node* n) noexcept {
        if (n == nullptr) return;
        destroy(n->left);
        destroy(n->right);
        delete n;
    }

    static Node* findNode(Node* n, const T& value) {
        if (n == nullptr) return nullptr;
        if (n->data == value) return n;
        Node* found = findNode(n->left, value);
        return found ? found : findNode(n->right, value);
    }

    static const Node* findParent(const Node* n, const T& value) {
        if (n == nullptr) return nullptr;
        if ((n->left && n->left->data == value) || (n->right && n->right->data == value)) return n;
        const Node* found = findParent(n->left, value);
        return found ? found : findParent(n->right, value);
    }

    template <typename Func>
    static void preorderRec(const Node* n, Func& visit) {
        if (n == nullptr) return;
        visit(n->data);              // Root
        preorderRec(n->left, visit); // Left
        preorderRec(n->right, visit);// Right
    }
    template <typename Func>
    static void inorderRec(const Node* n, Func& visit) {
        if (n == nullptr) return;
        inorderRec(n->left, visit);  // Left
        visit(n->data);              // Root
        inorderRec(n->right, visit); // Right
    }
    template <typename Func>
    static void postorderRec(const Node* n, Func& visit) {
        if (n == nullptr) return;
        postorderRec(n->left, visit);  // Left
        postorderRec(n->right, visit); // Right
        visit(n->data);                // Root
    }

    template <typename Func>
    static void layoutRec(const Node* n, int depth, int& x, bool hasParent,
                          int parentDepth, int parentX, Func& visit) {
        if (n == nullptr) return;
        // Children need our x, which is only known after the left subtree is
        // numbered. Compute our x first by counting the left subtree size.
        const int myX = x + sizeRec(n->left);
        layoutRec(n->left, depth + 1, x, true, depth, myX, visit);
        visit(n->data, depth, myX, hasParent, parentDepth, parentX);
        x = myX + 1;
        layoutRec(n->right, depth + 1, x, true, depth, myX, visit);
    }

    static int sizeRec(const Node* n) {
        return n == nullptr ? 0 : 1 + sizeRec(n->left) + sizeRec(n->right);
    }

    static int heightRec(const Node* n) {
        if (n == nullptr) return 0;
        const int l = heightRec(n->left);
        const int r = heightRec(n->right);
        return 1 + (l > r ? l : r);
    }
};

// ----------------------------------------------------------------------------
//  Binary Search Tree: left subtree < node < right subtree (no duplicates)
// ----------------------------------------------------------------------------
template <typename T>
class BinarySearchTree : public BinaryTree<T> {
    using Node = typename BinaryTree<T>::Node;

public:
    // O(h): walks down from the root and attaches a new leaf.
    // Returns false for duplicates.
    bool insert(const T& value) {
        if (this->root == nullptr) {
            this->root = new Node(value);
            this->count = 1;
            return true;
        }
        Node* cur = this->root;
        while (true) {
            if (value < cur->data) {
                if (cur->left == nullptr) { cur->left = new Node(value); break; }
                cur = cur->left;
            } else if (cur->data < value) {
                if (cur->right == nullptr) { cur->right = new Node(value); break; }
                cur = cur->right;
            } else {
                return false; // duplicate
            }
        }
        ++this->count;
        return true;
    }

    // O(h): uses the BST ordering to choose one branch per level.
    bool search(const T& value) const {
        const Node* cur = this->root;
        while (cur != nullptr) {
            if (value < cur->data) cur = cur->left;
            else if (cur->data < value) cur = cur->right;
            else return true;
        }
        return false;
    }

    // Same as search() but records every visited node (for visualization).
    bool searchPath(const T& value, LinkedList<T>& visited) const {
        const Node* cur = this->root;
        while (cur != nullptr) {
            visited.insertAtEnd(cur->data);
            if (value < cur->data) cur = cur->left;
            else if (cur->data < value) cur = cur->right;
            else return true;
        }
        return false;
    }

private:
    // A BST must keep its ordering, so manual placement is hidden.
    using BinaryTree<T>::setRoot;
    using BinaryTree<T>::addLeft;
    using BinaryTree<T>::addRight;
};

} // namespace ds
