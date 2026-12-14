#pragma once
// ============================================================================
//  Stack.h  -  Manually implemented generic Stack (LIFO)
//
//  Implementation : singly linked nodes, `topNode` pointer, size counter.
//  Complexity     : push O(1), pop O(1), peek O(1), clear O(n)
//  Used by        : GameManager (Undo system), Visualizer (Stack tab)
// ============================================================================

#include <cstddef>
#include <stdexcept>
#include <utility>

namespace ds {

template <typename T>
class Stack {
public:
    Stack() = default;
    ~Stack() { clear(); }

    // Copying would share nodes (shallow copy) -> disabled.
    Stack(const Stack&) = delete;
    Stack& operator=(const Stack&) = delete;

    // Moving transfers ownership of the nodes safely.
    Stack(Stack&& other) noexcept : topNode(other.topNode), count(other.count) {
        other.topNode = nullptr;
        other.count = 0;
    }
    Stack& operator=(Stack&& other) noexcept {
        if (this != &other) {
            clear();
            topNode = other.topNode;
            count = other.count;
            other.topNode = nullptr;
            other.count = 0;
        }
        return *this;
    }

    // O(1): new node becomes the top and points at the old top.
    void push(const T& value) {
        topNode = new Node(value, topNode);
        ++count;
    }

    // O(1): removes the top node and returns its value.
    T pop() {
        if (topNode == nullptr) {
            throw std::underflow_error("Stack::pop() called on an empty stack");
        }
        Node* oldTop = topNode;
        T value = std::move(oldTop->data);
        topNode = oldTop->next;
        delete oldTop;
        --count;
        return value;
    }

    // O(1): returns the top value without removing it.
    const T& peek() const {
        if (topNode == nullptr) {
            throw std::underflow_error("Stack::peek() called on an empty stack");
        }
        return topNode->data;
    }
    T& peek() {
        if (topNode == nullptr) {
            throw std::underflow_error("Stack::peek() called on an empty stack");
        }
        return topNode->data;
    }

    bool isEmpty() const noexcept { return topNode == nullptr; }
    std::size_t size() const noexcept { return count; }

    // O(n): deletes every node.
    void clear() noexcept {
        while (topNode != nullptr) {
            Node* next = topNode->next;
            delete topNode;
            topNode = next;
        }
        count = 0;
    }

    // Visits elements from TOP to BOTTOM (read-only, used by GUI/visualizer).
    template <typename Func>
    void forEach(Func visit) const {
        for (const Node* n = topNode; n != nullptr; n = n->next) {
            visit(n->data);
        }
    }

private:
    struct Node {
        T data;
        Node* next;
        Node(const T& d, Node* n) : data(d), next(n) {}
    };

    Node* topNode = nullptr;
    std::size_t count = 0;
};

} // namespace ds
