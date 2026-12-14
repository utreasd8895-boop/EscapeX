#pragma once
// ============================================================================
//  Queue.h  -  Manually implemented generic Queue (FIFO)
//
//  Implementation : singly linked nodes, `frontNode` + `rearNode` pointers,
//                   size counter.
//  Complexity     : enqueue O(1), dequeue O(1), front O(1), clear O(n)
//  Used by        : GameManager (Hint Request Queue), Graph::BFS,
//                   Visualizer (Queue tab)
// ============================================================================

#include <cstddef>
#include <stdexcept>
#include <utility>

namespace ds {

template <typename T>
class Queue {
public:
    Queue() = default;
    ~Queue() { clear(); }

    Queue(const Queue&) = delete;
    Queue& operator=(const Queue&) = delete;

    Queue(Queue&& other) noexcept
        : frontNode(other.frontNode), rearNode(other.rearNode), count(other.count) {
        other.frontNode = other.rearNode = nullptr;
        other.count = 0;
    }
    Queue& operator=(Queue&& other) noexcept {
        if (this != &other) {
            clear();
            frontNode = other.frontNode;
            rearNode = other.rearNode;
            count = other.count;
            other.frontNode = other.rearNode = nullptr;
            other.count = 0;
        }
        return *this;
    }

    // O(1): append after the rear node.
    void enqueue(const T& value) {
        Node* node = new Node(value);
        if (rearNode == nullptr) {          // empty queue
            frontNode = rearNode = node;
        } else {
            rearNode->next = node;
            rearNode = node;
        }
        ++count;
    }

    // O(1): remove from the front.
    T dequeue() {
        if (frontNode == nullptr) {
            throw std::underflow_error("Queue::dequeue() called on an empty queue");
        }
        Node* oldFront = frontNode;
        T value = std::move(oldFront->data);
        frontNode = oldFront->next;
        if (frontNode == nullptr) {         // queue became empty
            rearNode = nullptr;
        }
        delete oldFront;
        --count;
        return value;
    }

    const T& front() const {
        if (frontNode == nullptr) {
            throw std::underflow_error("Queue::front() called on an empty queue");
        }
        return frontNode->data;
    }

    const T& rear() const {
        if (rearNode == nullptr) {
            throw std::underflow_error("Queue::rear() called on an empty queue");
        }
        return rearNode->data;
    }

    bool isEmpty() const noexcept { return frontNode == nullptr; }
    std::size_t size() const noexcept { return count; }

    void clear() noexcept {
        while (frontNode != nullptr) {
            Node* next = frontNode->next;
            delete frontNode;
            frontNode = next;
        }
        rearNode = nullptr;
        count = 0;
    }

    // Visits elements from FRONT to REAR.
    template <typename Func>
    void forEach(Func visit) const {
        for (const Node* n = frontNode; n != nullptr; n = n->next) {
            visit(n->data);
        }
    }

private:
    struct Node {
        T data;
        Node* next = nullptr;
        explicit Node(const T& d) : data(d) {}
    };

    Node* frontNode = nullptr;
    Node* rearNode = nullptr;
    std::size_t count = 0;
};

} // namespace ds
