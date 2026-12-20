#pragma once
// ============================================================================
//  VisualizerWindow.h - six interactive tabs. Every button executes the real
//  operation on a real ds:: object owned by this window, then repaints.
// ============================================================================

#include <QWidget>

#include <string>

#include "DataStructures/BinaryTree.h"
#include "DataStructures/Graph.h"
#include "DataStructures/HashTable.h"
#include "DataStructures/LinkedList.h"
#include "DataStructures/Queue.h"
#include "DataStructures/Stack.h"

class QLabel;
class QLineEdit;
class QComboBox;
class QTabWidget;
class QVBoxLayout;
class DsCanvas;
class StackCanvas;
class QueueCanvas;
class ListCanvas;
class HashCanvas;
class TreeCanvas;
class GraphCanvas;

// The real structures live here, owned by MainWindow, so their contents
// survive when the page is rebuilt (e.g. after switching the language).
struct VisualizerModel {
    ds::Stack<std::string> stack;
    ds::Queue<std::string> queue;
    ds::LinkedList<std::string> list;
    ds::HashTable<std::string> hash{7};
    ds::BinarySearchTree<int> bst;
    ds::Graph graph;
};

class SortingWidget;

class VisualizerWindow : public QWidget {
    Q_OBJECT
public:
    explicit VisualizerWindow(VisualizerModel* model, QWidget* parent = nullptr);
    QTabWidget* tabWidget() const { return tabs; }
    SortingWidget* sortingWidget() const { return sorter; }

signals:
    void backRequested();

private:
    struct TabUi {
        QLabel* result = nullptr;
        QLabel* explanation = nullptr;
        QLabel* sizeInfo = nullptr;
    };

    QWidget* buildTab(DsCanvas* canvas, QWidget* controls, TabUi& ui, const QString& complexityHtml);
    static void setResult(TabUi& ui, const QString& text, bool ok);
    static void setExplanation(TabUi& ui, const QString& html);

    QWidget* buildStackTab();
    QWidget* buildQueueTab();
    QWidget* buildListTab();
    QWidget* buildHashTab();
    QWidget* buildTreeTab();
    QWidget* buildGraphTab();

    void updateSizes();
    bool readText(QLineEdit* edit, TabUi& ui, std::string& out);
    bool readInt(QLineEdit* edit, TabUi& ui, int& out, const QString& fieldName);

    QWidget* buildSortingTab();

    // the REAL structures (references into the shared model)
    ds::Stack<std::string>& stack;
    ds::Queue<std::string>& queue;
    ds::LinkedList<std::string>& list;
    ds::HashTable<std::string>& hash;
    ds::BinarySearchTree<int>& bst;
    ds::Graph& graph;
    SortingWidget* sorter = nullptr;

    QTabWidget* tabs = nullptr;
    StackCanvas* stackCanvas = nullptr;
    QueueCanvas* queueCanvas = nullptr;
    ListCanvas* listCanvas = nullptr;
    HashCanvas* hashCanvas = nullptr;
    TreeCanvas* treeCanvas = nullptr;
    GraphCanvas* graphCanvas = nullptr;

    TabUi stackUi, queueUi, listUi, hashUi, treeUi, graphUi;
};
