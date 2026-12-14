#pragma once
// ============================================================================
//  LinkedList.h  -  Manually implemented generic singly linked list
//
//  Implementation : `head` + `tail` pointers, size counter.
//  Complexity     : insertAtBeginning O(1), insertAtEnd O(1) (tail pointer),
//                   search O(n), deleteValue O(n), display O(n)
//  Used by        : Activity history, inventory, clues, room objects,
//                   tree traversals / BFS results, Visualizer (List tab)
// ============================================================================

#include <cstddef>
#include <ostream>
#include <utility>

namespace ds {

template <typename T>
class LinkedList {
public:
    LinkedList() = default;
    ~LinkedList() { clear(); }

    LinkedList(const LinkedList&) = delete;
    LinkedList& operator=(const LinkedList&) = delete;

    LinkedList(LinkedList&& other) noexcept
        : head(other.head), tail(other.tail), count(other.count) {
        other.head = other.tail = nullptr;
        other.count = 0;
    }
    LinkedList& operator=(LinkedList&& other) noexcept {
        if (this != &other) {
            clear();
            head = other.head;
            tail = other.tail;
            count = other.count;
            other.head = other.tail = nullptr;
            other.count = 0;
        }
        return *this;
    }

    // O(1)
    void insertAtBeginning(const T& value) {
        Node* node = new Node(value);
        node->next = head;
        head = node;
        if (tail == nullptr) {
            tail = node;
        }
        ++count;
    }

    // O(1) thanks to the tail pointer
    void insertAtEnd(const T& value) {
        Node* node = new Node(value);
        if (tail == nullptr) {
            head = tail = node;
        } else {
            tail->next = node;
            tail = node;
        }
        ++count;
    }

    // O(n): removes the FIRST node whose value equals `value`.
    // Handles head, middle and tail deletion. Returns false if not found.
    bool deleteValue(const T& value) {
        Node* prev = nullptr;
        Node* cur = head;
        while (cur != nullptr && !(cur->data == value)) {
            prev = cur;
            cur = cur->next;
        }
        if (cur == nullptr) {
            return false;
        }
        if (prev == nullptr) {          // deleting head
            head = cur->next;
        } else {
            prev->next = cur->next;
        }
        if (cur == tail) {              // deleting tail
            tail = prev;
        }
        delete cur;
        --count;
        return true;
    }

    // O(n): returns the 0-based index of `value`, or -1 if missing.
    int search(const T& value) const {
        int index = 0;
        for (const Node* n = head; n != nullptr; n = n->next, ++index) {
            if (n->data == value) {
                return index;
            }
        }
        return -1;
    }

    bool contains(const T& value) const { return search(value) != -1; }

    // O(n): returns a pointer to the first element matching `pred`, or nullptr.
    template <typename Pred>
    T* findIf(Pred pred) {
        for (Node* n = head; n != nullptr; n = n->next) {
            if (pred(n->data)) {
                return &n->data;
            }
        }
        return nullptr;
    }
    template <typename Pred>
    const T* findIf(Pred pred) const {
        for (const Node* n = head; n != nullptr; n = n->next) {
            if (pred(n->data)) {
                return &n->data;
            }
        }
        return nullptr;
    }

    // O(n): prints "a -> b -> c -> NULL"
    void display(std::ostream& out, const char* separator = " -> ") const {
        for (const Node* n = head; n != nullptr; n = n->next) {
            out << n->data << separator;
        }
        out << "NULL";
    }

    const T& front() const { return head->data; }   // precondition: !isEmpty()
    const T& back() const { return tail->data; }    // precondition: !isEmpty()

    bool isEmpty() const noexcept { return head == nullptr; }
    std::size_t size() const noexcept { return count; }

    void clear() noexcept {
        while (head != nullptr) {
            Node* next = head->next;
            delete head;
            head = next;
        }
        tail = nullptr;
        count = 0;
    }

    // Traverse from head to tail.
    template <typename Func>
    void forEach(Func visit) const {
        for (const Node* n = head; n != nullptr; n = n->next) {
            visit(n->data);
        }
    }

private:
    struct Node {
        T data;
        Node* next = nullptr;
        explicit Node(const T& d) : data(d) {}
    };

    Node* head = nullptr;
    Node* tail = nullptr;
    std::size_t count = 0;
};

} // namespace ds
