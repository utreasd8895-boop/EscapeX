// ============================================================================
//  DataStructureTests.cpp - unit tests for the six manual data structures
// ============================================================================

#include <sstream>
#include <string>

#include "../DataStructures/BinaryTree.h"
#include "../DataStructures/Graph.h"
#include "../DataStructures/HashTable.h"
#include "../DataStructures/LinkedList.h"
#include "../DataStructures/Queue.h"
#include "../DataStructures/Stack.h"
#include "TestFramework.h"

using namespace ds;

template <typename T>
static std::string listToString(const LinkedList<T>& list) {
    std::ostringstream out;
    bool first = true;
    list.forEach([&](const T& v) {
        if (!first) out << ",";
        out << v;
        first = false;
    });
    return out.str();
}

static void testStack() {
    testfw::section("Stack",
                    "push / pop / peek in LIFO order, forEach from top to bottom",
                    "pop & peek on an EMPTY stack throw, 1000 pushes, clear(), move");
    Stack<int> s;
    CHECK(s.isEmpty());
    CHECK(s.size() == 0);
    CHECK_THROWS(s.pop());
    CHECK_THROWS(s.peek());

    s.push(1);
    s.push(2);
    s.push(3);
    CHECK(s.size() == 3);
    CHECK(s.peek() == 3);

    // LIFO
    CHECK(s.pop() == 3);
    CHECK(s.pop() == 2);
    s.push(9);
    CHECK(s.pop() == 9);
    CHECK(s.pop() == 1);
    CHECK(s.isEmpty());

    for (int i = 0; i < 1000; ++i) s.push(i);
    CHECK(s.size() == 1000);
    s.clear();
    CHECK(s.isEmpty());
    CHECK(s.size() == 0);

    Stack<std::string> names;
    names.push("a");
    names.push("b");
    std::string order;
    names.forEach([&](const std::string& v) { order += v; });
    CHECK(order == "ba"); // top -> bottom

    Stack<std::string> moved(std::move(names));
    CHECK(moved.size() == 2);
    CHECK(names.isEmpty());
}

static void testQueue() {
    testfw::section("Queue",
                    "enqueue / dequeue / front in FIFO order",
                    "dequeue & front on an EMPTY queue throw, rear reset after emptying");
    Queue<int> q;
    CHECK(q.isEmpty());
    CHECK_THROWS(q.dequeue());
    CHECK_THROWS(q.front());

    q.enqueue(10);
    q.enqueue(20);
    q.enqueue(30);
    CHECK(q.size() == 3);
    CHECK(q.front() == 10);
    CHECK(q.rear() == 30);

    // FIFO
    CHECK(q.dequeue() == 10);
    CHECK(q.dequeue() == 20);
    q.enqueue(40);
    CHECK(q.front() == 30);
    CHECK(q.dequeue() == 30);
    CHECK(q.dequeue() == 40);
    CHECK(q.isEmpty());

    // rear pointer must be reset when the queue empties
    q.enqueue(5);
    CHECK(q.front() == 5);
    CHECK(q.rear() == 5);
    q.clear();
    CHECK(q.isEmpty());
    CHECK(q.size() == 0);
}

static void testLinkedList() {
    testfw::section("Linked List",
                    "insert at head and tail, search, display",
                    "delete HEAD, MIDDLE and TAIL, missing value, empty list, reuse after empty");
    LinkedList<int> list;
    CHECK(list.isEmpty());
    CHECK(list.search(1) == -1);
    CHECK(!list.deleteValue(1));

    list.insertAtEnd(2);
    list.insertAtEnd(3);
    list.insertAtBeginning(1);
    list.insertAtEnd(4);
    list.insertAtEnd(5);
    CHECK(list.size() == 5);
    CHECK(listToString(list) == "1,2,3,4,5");

    CHECK(list.search(1) == 0);
    CHECK(list.search(5) == 4);
    CHECK(list.search(42) == -1);

    CHECK(list.deleteValue(1));   // head
    CHECK(listToString(list) == "2,3,4,5");
    CHECK(list.deleteValue(4));   // middle
    CHECK(listToString(list) == "2,3,5");
    CHECK(list.deleteValue(5));   // tail
    CHECK(listToString(list) == "2,3");
    CHECK(list.back() == 3);

    list.insertAtEnd(6);          // tail pointer still valid after tail delete
    CHECK(listToString(list) == "2,3,6");

    std::ostringstream out;
    list.display(out);
    CHECK(out.str() == "2 -> 3 -> 6 -> NULL");

    CHECK(list.deleteValue(2));
    CHECK(list.deleteValue(3));
    CHECK(list.deleteValue(6));
    CHECK(list.isEmpty());
    list.insertAtEnd(7);          // works after becoming empty
    CHECK(list.front() == 7 && list.back() == 7);
    list.clear();
    CHECK(list.size() == 0);
}

static void testHashTable() {
    testfw::section("Hash Table",
                    "insert / search / update / remove / display",
                    "forced COLLISIONS, remove from head/middle/tail of a chain, negative keys, empty buckets");
    HashTable<std::string> table(5);
    CHECK(table.isEmpty());
    CHECK(table.search(1) == nullptr);
    CHECK(!table.remove(1));
    for (std::size_t i = 0; i < table.capacity(); ++i) CHECK(table.bucketLength(i) == 0);

    CHECK(table.insert(101, "Lab"));
    CHECK(table.insert(102, "Archive"));
    CHECK(table.insert(103, "Control"));
    CHECK(table.size() == 3);
    CHECK(*table.search(102) == "Archive");
    CHECK(table.search(999) == nullptr);

    // Update existing key -> no new entry
    CHECK(!table.insert(102, "Archive v2"));
    CHECK(table.size() == 3);
    CHECK(*table.search(102) == "Archive v2");

    // Force collisions: 1, 6, 11, 16 all hash to bucket 1 when capacity = 5
    HashTable<int> c(5);
    CHECK(c.hash(1) == c.hash(6));
    c.insert(1, 100);
    c.insert(6, 600);
    c.insert(11, 1100);
    c.insert(16, 1600);
    CHECK(c.bucketLength(1) == 4);
    CHECK(c.bucketLength(0) == 0);
    CHECK(*c.search(1) == 100 && *c.search(6) == 600 && *c.search(11) == 1100 && *c.search(16) == 1600);

    // Remove colliding keys: middle, head and tail of the chain
    CHECK(c.remove(6));
    CHECK(c.search(6) == nullptr);
    CHECK(*c.search(11) == 1100);
    CHECK(c.remove(16));          // head (most recently inserted)
    CHECK(c.remove(1));           // tail
    CHECK(c.bucketLength(1) == 1);
    CHECK(*c.search(11) == 1100);
    CHECK(c.size() == 1);

    // Negative keys
    CHECK(c.hash(-3) < c.capacity());
    c.insert(-3, -30);
    CHECK(*c.search(-3) == -30);

    std::ostringstream out;
    c.display(out);
    CHECK(out.str().find("(11: 1100)") != std::string::npos);

    c.clear();
    CHECK(c.isEmpty());
    CHECK(c.search(11) == nullptr);
}

static void testBinaryTree() {
    testfw::section("Binary Search Tree",
                    "insert, search, preorder / inorder / postorder, parent lookup",
                    "empty tree, DUPLICATE insert, missing value, clear() then reuse");
    BinarySearchTree<int> bst;
    CHECK(bst.isEmpty());
    CHECK(!bst.search(5));
    CHECK(bst.height() == 0);

    for (int v : {50, 30, 70, 20, 40, 60, 80}) CHECK(bst.insert(v));
    CHECK(!bst.insert(40));       // duplicate
    CHECK(bst.size() == 7);
    CHECK(bst.height() == 3);

    CHECK(bst.search(60));
    CHECK(bst.search(20));
    CHECK(!bst.search(65));

    LinkedList<int> pre, in, post;
    bst.preorder(pre);
    bst.inorder(in);
    bst.postorder(post);
    CHECK(listToString(pre) == "50,30,20,40,70,60,80");
    CHECK(listToString(in) == "20,30,40,50,60,70,80");
    CHECK(listToString(post) == "20,40,30,60,80,70,50");

    LinkedList<int> path;
    CHECK(bst.searchPath(60, path));
    CHECK(listToString(path) == "50,70,60");

    int parent = 0;
    CHECK(bst.parentOf(60, parent) && parent == 70);
    CHECK(!bst.parentOf(50, parent));

    // layout: x is in-order index
    int rootX = -1;
    bst.layout([&](int v, int depth, int x, bool, int, int) {
        if (v == 50) { rootX = x; CHECK(depth == 0); }
    });
    CHECK(rootX == 3);

    bst.clear();
    CHECK(bst.isEmpty());
    CHECK(bst.size() == 0);
    CHECK(!bst.search(50));
    CHECK(bst.insert(1));         // usable after clear

    testfw::section("Binary Tree (puzzle progression)",
                    "root 101 with children 102 and 103",
                    "second root rejected, occupied slot, missing parent");
    BinaryTree<int> prog;
    CHECK(prog.setRoot(101));
    CHECK(!prog.setRoot(999));
    CHECK(prog.addLeft(101, 102));
    CHECK(prog.addRight(101, 103));
    CHECK(!prog.addLeft(101, 104)); // slot taken
    CHECK(!prog.addLeft(555, 104)); // missing parent
    CHECK(prog.contains(103));
    CHECK(prog.parentOf(103, parent) && parent == 101);
    const int* l = nullptr;
    const int* r = nullptr;
    CHECK(prog.childrenOf(101, l, r) && *l == 102 && *r == 103);
    LinkedList<int> p2;
    prog.preorder(p2);
    CHECK(listToString(p2) == "101,102,103");
}

static void testGraph() {
    testfw::section("Graph (adjacency matrix + BFS)",
                    "add vertices/edges, connectivity, BFS order, shortest path",
                    "DISCONNECTED vertex, duplicate edge, self-loop, missing vertex, 10-vertex limit");
    Graph g;
    CHECK(g.isEmpty());
    CHECK(g.addVertex(1, "Lab"));
    CHECK(g.addVertex(2, "Archive"));
    CHECK(g.addVertex(3, "Control"));
    CHECK(g.addVertex(4, "Storage"));
    CHECK(g.addVertex(5, "Isolated"));
    CHECK(!g.addVertex(1));       // duplicate
    CHECK(g.addEdge(1, 2));
    CHECK(g.addEdge(2, 3));
    CHECK(g.addEdge(1, 4));
    CHECK(g.addEdge(4, 3));
    CHECK(!g.addEdge(1, 2));      // duplicate
    CHECK(!g.addEdge(1, 1));      // self loop
    CHECK(!g.addEdge(1, 99));     // missing vertex
    CHECK(g.edgeCount() == 4);

    CHECK(g.isConnected(1, 2));
    CHECK(g.isConnected(2, 1));   // undirected
    CHECK(!g.isConnected(1, 3));
    CHECK(g.isReachable(1, 3));
    CHECK(!g.isReachable(1, 5));  // disconnected vertex

    LinkedList<int> order;
    g.BFS(1, order);
    CHECK(listToString(order) == "1,2,4,3");

    LinkedList<int> isolated;
    g.BFS(5, isolated);
    CHECK(listToString(isolated) == "5");

    LinkedList<int> path;
    CHECK(g.shortestPath(1, 3, path));
    CHECK(listToString(path) == "1,2,3");
    LinkedList<int> none;
    CHECK(!g.shortestPath(1, 5, none));
    CHECK(none.isEmpty());
    LinkedList<int> self;
    CHECK(g.shortestPath(2, 2, self) && listToString(self) == "2");

    LinkedList<int> missing;
    g.BFS(42, missing);
    CHECK(missing.isEmpty());

    // capacity limit
    Graph full;
    for (int i = 0; i < Graph::MAX_VERTICES; ++i) CHECK(full.addVertex(i));
    CHECK(!full.addVertex(100));

    g.clear();
    CHECK(g.vertexCount() == 0);
    CHECK(!g.hasVertex(1));
}

// Called by Tests/AllTests.cpp (the main that runs every test).
int runDataStructureTests() {
    testfw::suite("PART 1 - The six data structures");
    testStack();
    testQueue();
    testLinkedList();
    testHashTable();
    testBinaryTree();
    testGraph();
    return testfw::summary("DataStructureTests");
}

#ifndef ESCAPEX_ALL_TESTS
// Stand-alone executable: run only this file's tests.
int main() {
    const int result = runDataStructureTests();
    testfw::finalReport();
    return result;
}
#endif
