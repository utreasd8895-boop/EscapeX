#pragma once
// ============================================================================
//  DsCanvas.h - custom-painted views of the REAL data-structure objects.
//  Each canvas holds a const pointer to a structure owned by the
//  VisualizerWindow and only READS it through the public API (forEach,
//  layout, ...). Every button in the visualizer changes the real structure,
//  then calls refresh() to repaint.
// ============================================================================

#include <QList>
#include <QMap>
#include <QPair>
#include <QSet>
#include <QString>
#include <QWidget>

#include <climits>
#include <string>

#include "DataStructures/BinaryTree.h"
#include "DataStructures/Graph.h"
#include "DataStructures/HashTable.h"
#include "DataStructures/LinkedList.h"
#include "DataStructures/Queue.h"
#include "DataStructures/Stack.h"

class QPainter;

class DsCanvas : public QWidget {
    Q_OBJECT
public:
    explicit DsCanvas(QWidget* parent = nullptr);
    void refresh();                         // resize to content + repaint
    QSize sizeHint() const override;

protected:
    enum class NodeStyle { Normal, Highlight, Accent, Found };

    void paintEvent(QPaintEvent* event) override;
    virtual QSize contentSize() const = 0;
    virtual void paintContent(QPainter& p) = 0;
    virtual bool isEmptyStructure() const = 0;
    virtual QString emptyMessage() const { return tr("The structure is empty"); }

    static void drawNode(QPainter& p, const QRectF& r, const QString& text, NodeStyle style);
    static void drawArrow(QPainter& p, const QPointF& from, const QPointF& to, const QColor& color);
    static void drawTag(QPainter& p, const QPointF& center, const QString& text, const QColor& color);
    static QColor styleColor(NodeStyle style);
};

// ---------------------------------------------------------------- Stack ----
class StackCanvas : public DsCanvas {
    Q_OBJECT
public:
    explicit StackCanvas(const ds::Stack<std::string>* stack, QWidget* parent = nullptr);
    void setHighlightTop(bool on) { highlightTop = on; }

protected:
    QSize contentSize() const override;
    void paintContent(QPainter& p) override;
    bool isEmptyStructure() const override { return stack->isEmpty(); }

private:
    const ds::Stack<std::string>* stack;
    bool highlightTop = false;
};

// ---------------------------------------------------------------- Queue ----
class QueueCanvas : public DsCanvas {
    Q_OBJECT
public:
    explicit QueueCanvas(const ds::Queue<std::string>* queue, QWidget* parent = nullptr);
    void setHighlightFront(bool on) { highlightFront = on; }
    void setHighlightRear(bool on) { highlightRear = on; }

protected:
    QSize contentSize() const override;
    void paintContent(QPainter& p) override;
    bool isEmptyStructure() const override { return queue->isEmpty(); }

private:
    const ds::Queue<std::string>* queue;
    bool highlightFront = false;
    bool highlightRear = false;
};

// ----------------------------------------------------------- LinkedList ----
class ListCanvas : public DsCanvas {
    Q_OBJECT
public:
    explicit ListCanvas(const ds::LinkedList<std::string>* list, QWidget* parent = nullptr);
    void setFoundIndex(int index) { foundIndex = index; }
    void setTraversal(bool on) { traversal = on; }
    void clearMarks() { foundIndex = -1; traversal = false; }

protected:
    QSize contentSize() const override;
    void paintContent(QPainter& p) override;
    bool isEmptyStructure() const override { return list->isEmpty(); }

private:
    const ds::LinkedList<std::string>* list;
    int foundIndex = -1;
    bool traversal = false;
};

// ------------------------------------------------------------ HashTable ----
class HashCanvas : public DsCanvas {
    Q_OBJECT
public:
    explicit HashCanvas(const ds::HashTable<std::string>* table, QWidget* parent = nullptr);
    void setHighlightKey(int key) { highlightKey = key; hasHighlight = true; }
    void setHighlightBucket(int bucket) { highlightBucket = bucket; }
    void clearMarks() { hasHighlight = false; highlightBucket = -1; }

protected:
    QSize contentSize() const override;
    void paintContent(QPainter& p) override;
    bool isEmptyStructure() const override { return false; }   // buckets always shown

private:
    const ds::HashTable<std::string>* table;
    int highlightKey = 0;
    bool hasHighlight = false;
    int highlightBucket = -1;
};

// ----------------------------------------------------------- BinaryTree ----
class TreeCanvas : public DsCanvas {
    Q_OBJECT
public:
    explicit TreeCanvas(const ds::BinaryTree<int>* tree, QWidget* parent = nullptr);
    void setHighlighted(const QSet<int>& values, int found = INT_MIN);
    void setOrder(const QMap<int, int>& orderByValue) { order = orderByValue; }
    void clearMarks() { highlighted.clear(); order.clear(); foundValue = INT_MIN; }

protected:
    QSize contentSize() const override;
    void paintContent(QPainter& p) override;
    bool isEmptyStructure() const override { return tree->isEmpty(); }
    QString emptyMessage() const override { return tr("The tree is empty - insert a value"); }

private:
    const ds::BinaryTree<int>* tree;
    QSet<int> highlighted;
    QMap<int, int> order;
    int foundValue = INT_MIN;
};

// ---------------------------------------------------------------- Graph ----
class GraphCanvas : public DsCanvas {
    Q_OBJECT
public:
    explicit GraphCanvas(const ds::Graph* graph, QWidget* parent = nullptr);
    void setOrder(const QMap<int, int>& orderById) { order = orderById; }
    void setPath(const QList<int>& pathIds);
    void clearMarks() { order.clear(); pathVertices.clear(); pathEdges.clear(); }

protected:
    QSize contentSize() const override;
    void paintContent(QPainter& p) override;
    bool isEmptyStructure() const override { return graph->isEmpty(); }
    QString emptyMessage() const override { return tr("The graph is empty - add vertices"); }

private:
    QPointF vertexPos(int index, int total) const;

    const ds::Graph* graph;
    QMap<int, int> order;
    QSet<int> pathVertices;
    QSet<QPair<int, int>> pathEdges;
};
