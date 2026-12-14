#include "VisualizerWindow.h"

#include <QComboBox>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QIntValidator>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QScrollArea>
#include <QTabWidget>
#include <QVBoxLayout>

#include <sstream>

#include "DsCanvas.h"

namespace {
QString qs(const std::string& s) { return QString::fromStdString(s); }

QPushButton* makeButton(const QString& text, const char* objectName = nullptr) {
    auto* b = new QPushButton(text);
    b->setCursor(Qt::PointingHandCursor);
    if (objectName) b->setObjectName(QString::fromLatin1(objectName));
    return b;
}

QLineEdit* makeEdit(const QString& placeholder, bool integer = false) {
    auto* e = new QLineEdit;
    e->setPlaceholderText(placeholder);
    if (integer) {
        e->setValidator(new QIntValidator(-999, 999, e));
        e->setMaxLength(4);
    } else {
        e->setMaxLength(12);
    }
    return e;
}

QLabel* sectionLabel(const QString& text) {
    auto* l = new QLabel(text.toUpper());
    l->setObjectName(QStringLiteral("sectionLabel"));
    return l;
}

QString complexityTable(const QList<QPair<QString, QString>>& rows) {
    QString html = QStringLiteral("<table cellspacing='0' cellpadding='4' width='100%'>");
    for (const auto& r : rows) {
        html += QStringLiteral("<tr><td style='color:#cbd5e1;'>%1</td>"
                               "<td align='right' style='color:#22d3ee;font-weight:700;'>%2</td></tr>")
                    .arg(r.first, r.second);
    }
    return html + QStringLiteral("</table>");
}

QString joinList(const ds::LinkedList<int>& l, const QString& sep) {
    QStringList parts;
    l.forEach([&parts](int v) { parts << QString::number(v); });
    return parts.join(sep);
}
} // namespace

// ============================================================================
VisualizerWindow::VisualizerWindow(QWidget* parent) : QWidget(parent) {
    setObjectName(QStringLiteral("page"));
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(18, 14, 18, 18);
    root->setSpacing(12);

    auto* top = new QHBoxLayout;
    auto* back = makeButton(tr("←  Main Menu"));
    connect(back, &QPushButton::clicked, this, &VisualizerWindow::backRequested);
    auto* title = new QLabel(QStringLiteral(
        "<span style='color:#e2e8f0;font-size:20px;font-weight:800;'>Data Structures Lab</span>"
        "<span style='color:#94a3b8;'>&nbsp;&nbsp;- every button runs on the same C++ classes the game uses</span>"));
    top->addWidget(back);
    top->addSpacing(12);
    top->addWidget(title, 1);
    root->addLayout(top);

    tabs = new QTabWidget;
    tabs->addTab(buildStackTab(), tr("Stack"));
    tabs->addTab(buildQueueTab(), tr("Queue"));
    tabs->addTab(buildListTab(), tr("Linked List"));
    tabs->addTab(buildHashTab(), tr("Hash Table"));
    tabs->addTab(buildTreeTab(), tr("Binary Tree"));
    tabs->addTab(buildGraphTab(), tr("Graph"));
    root->addWidget(tabs, 1);
    updateSizes();
}

QWidget* VisualizerWindow::buildTab(DsCanvas* canvas, QWidget* controls, TabUi& ui, const QString& complexityHtml) {
    auto* page = new QWidget;
    auto* h = new QHBoxLayout(page);
    h->setContentsMargins(14, 14, 14, 14);
    h->setSpacing(14);

    auto* area = new QScrollArea;
    area->setWidget(canvas);
    area->setWidgetResizable(true);
    area->setObjectName(QStringLiteral("canvasArea"));
    h->addWidget(area, 1);

    auto* side = new QFrame;
    side->setObjectName(QStringLiteral("panel"));
    side->setFixedWidth(360);
    auto* sideOuter = new QVBoxLayout(side);
    sideOuter->setContentsMargins(2, 2, 2, 2);
    auto* inner = new QWidget;
    auto* v = new QVBoxLayout(inner);
    v->setContentsMargins(14, 14, 14, 14);
    v->setSpacing(10);

    v->addWidget(sectionLabel(tr("Operations")));
    v->addWidget(controls);

    ui.sizeInfo = new QLabel;
    ui.sizeInfo->setObjectName(QStringLiteral("muted"));
    v->addWidget(ui.sizeInfo);

    v->addWidget(sectionLabel(tr("Result")));
    auto* resultCard = new QFrame;
    resultCard->setObjectName(QStringLiteral("card"));
    auto* rc = new QVBoxLayout(resultCard);
    rc->setContentsMargins(12, 10, 12, 10);
    ui.result = new QLabel(tr("Choose an operation."));
    ui.result->setWordWrap(true);
    ui.result->setTextInteractionFlags(Qt::TextSelectableByMouse);
    rc->addWidget(ui.result);
    v->addWidget(resultCard);

    v->addWidget(sectionLabel(tr("How it works")));
    ui.explanation = new QLabel;
    ui.explanation->setWordWrap(true);
    ui.explanation->setTextFormat(Qt::RichText);
    ui.explanation->setObjectName(QStringLiteral("muted"));
    v->addWidget(ui.explanation);

    v->addWidget(sectionLabel(tr("Time complexity")));
    auto* cx = new QLabel(complexityHtml);
    cx->setTextFormat(Qt::RichText);
    v->addWidget(cx);
    v->addStretch();

    auto* sideScroll = new QScrollArea;
    sideScroll->setWidget(inner);
    sideScroll->setWidgetResizable(true);
    sideScroll->setFrameShape(QFrame::NoFrame);
    sideScroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    sideOuter->addWidget(sideScroll);
    h->addWidget(side);
    return page;
}

void VisualizerWindow::setResult(TabUi& ui, const QString& text, bool ok) {
    ui.result->setText(text);
    ui.result->setStyleSheet(ok ? QStringLiteral("color:#34d399;font-weight:600;")
                                : QStringLiteral("color:#f87171;font-weight:600;"));
}

void VisualizerWindow::setExplanation(TabUi& ui, const QString& html) { ui.explanation->setText(html); }

bool VisualizerWindow::readText(QLineEdit* edit, TabUi& ui, std::string& out) {
    const QString t = edit->text().trimmed();
    if (t.isEmpty()) {
        setResult(ui, tr("Please type a value first."), false);
        edit->setFocus();
        return false;
    }
    out = t.toStdString();
    return true;
}

bool VisualizerWindow::readInt(QLineEdit* edit, TabUi& ui, int& out, const QString& fieldName) {
    bool ok = false;
    const int v = edit->text().trimmed().toInt(&ok);
    if (!ok) {
        setResult(ui, tr("Please enter a whole number for %1.").arg(fieldName), false);
        edit->setFocus();
        return false;
    }
    out = v;
    return true;
}

void VisualizerWindow::updateSizes() {
    stackUi.sizeInfo->setText(tr("size() = %1   isEmpty() = %2").arg(stack.size()).arg(stack.isEmpty() ? "true" : "false"));
    queueUi.sizeInfo->setText(tr("size() = %1   isEmpty() = %2").arg(queue.size()).arg(queue.isEmpty() ? "true" : "false"));
    listUi.sizeInfo->setText(tr("size() = %1   isEmpty() = %2").arg(list.size()).arg(list.isEmpty() ? "true" : "false"));
    hashUi.sizeInfo->setText(tr("size() = %1   capacity = %2   load factor = %3")
                                 .arg(hash.size())
                                 .arg(hash.capacity())
                                 .arg(hash.loadFactor(), 0, 'f', 2));
    treeUi.sizeInfo->setText(tr("size() = %1   height = %2").arg(bst.size()).arg(bst.height()));
    graphUi.sizeInfo->setText(tr("vertices = %1 / %2   edges = %3")
                                  .arg(graph.vertexCount())
                                  .arg(ds::Graph::MAX_VERTICES)
                                  .arg(graph.edgeCount()));
}

// ============================================================================
//  STACK
// ============================================================================
QWidget* VisualizerWindow::buildStackTab() {
    stackCanvas = new StackCanvas(&stack);
    auto* controls = new QWidget;
    auto* g = new QGridLayout(controls);
    g->setContentsMargins(0, 0, 0, 0);
    auto* value = makeEdit(tr("Value, e.g. Key"));
    auto* push = makeButton(tr("Push"), "primary");
    auto* pop = makeButton(tr("Pop"));
    auto* peek = makeButton(tr("Peek"));
    auto* clear = makeButton(tr("Clear"), "danger");
    g->addWidget(value, 0, 0, 1, 2);
    g->addWidget(push, 1, 0);
    g->addWidget(pop, 1, 1);
    g->addWidget(peek, 2, 0);
    g->addWidget(clear, 2, 1);

    QWidget* tab = buildTab(stackCanvas, controls, stackUi,
                            complexityTable({{"push()", "O(1)"}, {"pop()", "O(1)"}, {"peek()", "O(1)"},
                                             {"clear()", "O(n)"}, {"Space", "O(n)"}}));
    setExplanation(stackUi, tr("A <b>Stack</b> is LIFO (Last In, First Out). It is built from singly linked "
                               "nodes; <b>topNode</b> points at the last pushed node. In the game this exact "
                               "class stores <b>Undo</b> actions."));

    connect(push, &QPushButton::clicked, this, [=]() {
        std::string v;
        if (!readText(value, stackUi, v)) return;
        stack.push(v);
        value->clear();
        stackCanvas->setHighlightTop(true);
        setResult(stackUi, tr("push(\"%1\") done.").arg(qs(v)), true);
        setExplanation(stackUi, tr("A new node is allocated, its <b>next</b> points to the old TOP, then "
                                   "<b>topNode</b> moves to the new node. No traversal is needed: <b>O(1)</b>."));
        stackCanvas->refresh();
        updateSizes();
    });
    connect(value, &QLineEdit::returnPressed, push, &QPushButton::click);
    connect(pop, &QPushButton::clicked, this, [=]() {
        if (stack.isEmpty()) {
            setResult(stackUi, tr("Stack underflow: the stack is empty."), false);
            return;
        }
        const std::string v = stack.pop();
        stackCanvas->setHighlightTop(false);
        setResult(stackUi, tr("pop() returned \"%1\".").arg(qs(v)), true);
        setExplanation(stackUi, tr("The value of the TOP node is saved, <b>topNode</b> moves to the next "
                                   "node and the old node is deleted (no memory leak): <b>O(1)</b>."));
        stackCanvas->refresh();
        updateSizes();
    });
    connect(peek, &QPushButton::clicked, this, [=]() {
        if (stack.isEmpty()) {
            setResult(stackUi, tr("peek(): the stack is empty."), false);
            return;
        }
        stackCanvas->setHighlightTop(true);
        setResult(stackUi, tr("peek() = \"%1\" (not removed).").arg(qs(stack.peek())), true);
        setExplanation(stackUi, tr("peek() only reads <b>topNode->data</b>; nothing changes: <b>O(1)</b>."));
        stackCanvas->refresh();
    });
    connect(clear, &QPushButton::clicked, this, [=]() {
        stack.clear();
        setResult(stackUi, tr("clear(): every node was deleted."), true);
        setExplanation(stackUi, tr("clear() walks from TOP to bottom deleting each node: <b>O(n)</b>."));
        stackCanvas->refresh();
        updateSizes();
    });
    return tab;
}

// ============================================================================
//  QUEUE
// ============================================================================
QWidget* VisualizerWindow::buildQueueTab() {
    queueCanvas = new QueueCanvas(&queue);
    auto* controls = new QWidget;
    auto* g = new QGridLayout(controls);
    g->setContentsMargins(0, 0, 0, 0);
    auto* value = makeEdit(tr("Value, e.g. Hint101"));
    auto* enq = makeButton(tr("Enqueue"), "primary");
    auto* deq = makeButton(tr("Dequeue"));
    auto* front = makeButton(tr("Front"));
    auto* clear = makeButton(tr("Clear"), "danger");
    g->addWidget(value, 0, 0, 1, 2);
    g->addWidget(enq, 1, 0);
    g->addWidget(deq, 1, 1);
    g->addWidget(front, 2, 0);
    g->addWidget(clear, 2, 1);

    QWidget* tab = buildTab(queueCanvas, controls, queueUi,
                            complexityTable({{"enqueue()", "O(1)"}, {"dequeue()", "O(1)"}, {"front()", "O(1)"},
                                             {"clear()", "O(n)"}, {"Space", "O(n)"}}));
    setExplanation(queueUi, tr("A <b>Queue</b> is FIFO (First In, First Out). Two pointers are kept: "
                               "<b>frontNode</b> (remove here) and <b>rearNode</b> (add here). The game uses it "
                               "for the <b>Hint Request Queue</b> and the Graph uses it inside <b>BFS</b>."));

    connect(enq, &QPushButton::clicked, this, [=]() {
        std::string v;
        if (!readText(value, queueUi, v)) return;
        queue.enqueue(v);
        value->clear();
        queueCanvas->setHighlightFront(false);
        queueCanvas->setHighlightRear(true);
        setResult(queueUi, tr("enqueue(\"%1\") done.").arg(qs(v)), true);
        setExplanation(queueUi, tr("The new node is linked after <b>rearNode</b> and becomes the new REAR. "
                                   "Thanks to the rear pointer this is <b>O(1)</b>."));
        queueCanvas->refresh();
        updateSizes();
    });
    connect(value, &QLineEdit::returnPressed, enq, &QPushButton::click);
    connect(deq, &QPushButton::clicked, this, [=]() {
        if (queue.isEmpty()) {
            setResult(queueUi, tr("Queue underflow: the queue is empty."), false);
            return;
        }
        const std::string v = queue.dequeue();
        queueCanvas->setHighlightRear(false);
        queueCanvas->setHighlightFront(true);
        setResult(queueUi, tr("dequeue() returned \"%1\".").arg(qs(v)), true);
        setExplanation(queueUi, tr("<b>frontNode</b> moves to the next node and the old node is deleted. "
                                   "If the queue becomes empty, <b>rearNode</b> is reset too: <b>O(1)</b>."));
        queueCanvas->refresh();
        updateSizes();
    });
    connect(front, &QPushButton::clicked, this, [=]() {
        if (queue.isEmpty()) {
            setResult(queueUi, tr("front(): the queue is empty."), false);
            return;
        }
        queueCanvas->setHighlightRear(false);
        queueCanvas->setHighlightFront(true);
        setResult(queueUi, tr("front() = \"%1\"").arg(qs(queue.front())), true);
        setExplanation(queueUi, tr("front() reads the FRONT node without removing it: <b>O(1)</b>."));
        queueCanvas->refresh();
    });
    connect(clear, &QPushButton::clicked, this, [=]() {
        queue.clear();
        setResult(queueUi, tr("clear(): the queue is empty."), true);
        queueCanvas->refresh();
        updateSizes();
    });
    return tab;
}

// ============================================================================
//  LINKED LIST
// ============================================================================
QWidget* VisualizerWindow::buildListTab() {
    listCanvas = new ListCanvas(&list);
    auto* controls = new QWidget;
    auto* g = new QGridLayout(controls);
    g->setContentsMargins(0, 0, 0, 0);
    auto* value = makeEdit(tr("Value, e.g. Lab"));
    auto* where = new QComboBox;
    where->addItems({tr("Insert at end (tail)"), tr("Insert at beginning (head)")});
    auto* insert = makeButton(tr("Insert"), "primary");
    auto* del = makeButton(tr("Delete"));
    auto* search = makeButton(tr("Search"));
    auto* traverse = makeButton(tr("Traverse"));
    auto* clear = makeButton(tr("Clear"), "danger");
    g->addWidget(value, 0, 0, 1, 2);
    g->addWidget(where, 1, 0, 1, 2);
    g->addWidget(insert, 2, 0);
    g->addWidget(del, 2, 1);
    g->addWidget(search, 3, 0);
    g->addWidget(traverse, 3, 1);
    g->addWidget(clear, 4, 0, 1, 2);

    QWidget* tab = buildTab(listCanvas, controls, listUi,
                            complexityTable({{"insertAtBeginning()", "O(1)"}, {"insertAtEnd() (tail ptr)", "O(1)"},
                                             {"search()", "O(n)"}, {"deleteValue()", "O(n)"},
                                             {"display() / traverse", "O(n)"}}));
    setExplanation(listUi, tr("A singly <b>Linked List</b> with <b>head</b> and <b>tail</b> pointers. Each node "
                              "stores data and a <b>next</b> pointer. The game keeps the <b>activity history</b>, "
                              "inventory and clues in this class."));

    connect(insert, &QPushButton::clicked, this, [=]() {
        std::string v;
        if (!readText(value, listUi, v)) return;
        const bool atEnd = where->currentIndex() == 0;
        if (atEnd) list.insertAtEnd(v);
        else list.insertAtBeginning(v);
        value->clear();
        listCanvas->clearMarks();
        listCanvas->setFoundIndex(atEnd ? static_cast<int>(list.size()) - 1 : 0);
        setResult(listUi, atEnd ? tr("insertAtEnd(\"%1\") done.").arg(qs(v))
                                : tr("insertAtBeginning(\"%1\") done.").arg(qs(v)), true);
        setExplanation(listUi, atEnd ? tr("The old <b>tail->next</b> now points to the new node and <b>tail</b> "
                                          "moves to it. No traversal thanks to the tail pointer: <b>O(1)</b>.")
                                     : tr("The new node's <b>next</b> points to the old head, then <b>head</b> "
                                          "moves to the new node: <b>O(1)</b>."));
        listCanvas->refresh();
        updateSizes();
    });
    connect(value, &QLineEdit::returnPressed, insert, &QPushButton::click);
    connect(del, &QPushButton::clicked, this, [=]() {
        std::string v;
        if (!readText(value, listUi, v)) return;
        const int index = list.search(v);
        listCanvas->clearMarks();
        if (!list.deleteValue(v)) {
            setResult(listUi, tr("\"%1\" was not found - nothing deleted.").arg(qs(v)), false);
        } else {
            const QString where2 = index == 0 ? tr("head") : (index == static_cast<int>(list.size()) ? tr("tail") : tr("middle"));
            setResult(listUi, tr("deleteValue(\"%1\") removed the %2 node (index %3).").arg(qs(v), where2).arg(index), true);
        }
        setExplanation(listUi, tr("We walk with <b>prev</b> and <b>cur</b> until the value is found, then link "
                                  "<b>prev->next</b> to <b>cur->next</b> and delete <b>cur</b>. Deleting the head "
                                  "moves <b>head</b>; deleting the tail moves <b>tail</b> back: <b>O(n)</b>."));
        listCanvas->refresh();
        updateSizes();
    });
    connect(search, &QPushButton::clicked, this, [=]() {
        std::string v;
        if (!readText(value, listUi, v)) return;
        const int index = list.search(v);
        listCanvas->clearMarks();
        listCanvas->setFoundIndex(index);
        if (index >= 0) setResult(listUi, tr("search(\"%1\") found it at index %2.").arg(qs(v)).arg(index), true);
        else setResult(listUi, tr("search(\"%1\") = -1 (not in the list).").arg(qs(v)), false);
        setExplanation(listUi, tr("Search starts at <b>head</b> and follows <b>next</b> pointers one node at a "
                                  "time until the value or NULL is reached: <b>O(n)</b>."));
        listCanvas->refresh();
    });
    connect(traverse, &QPushButton::clicked, this, [=]() {
        if (list.isEmpty()) {
            setResult(listUi, tr("The list is empty: head = NULL."), false);
            return;
        }
        std::ostringstream out;
        list.display(out);
        listCanvas->clearMarks();
        listCanvas->setTraversal(true);
        setResult(listUi, tr("display(): %1").arg(qs(out.str())), true);
        setExplanation(listUi, tr("Traversal visits every node from <b>head</b> to <b>tail</b> (numbers show the "
                                  "visiting order): <b>O(n)</b>."));
        listCanvas->refresh();
    });
    connect(clear, &QPushButton::clicked, this, [=]() {
        list.clear();
        listCanvas->clearMarks();
        setResult(listUi, tr("clear(): all nodes deleted, head = tail = NULL."), true);
        listCanvas->refresh();
        updateSizes();
    });
    return tab;
}

// ============================================================================
//  HASH TABLE
// ============================================================================
QWidget* VisualizerWindow::buildHashTab() {
    hashCanvas = new HashCanvas(&hash);
    auto* controls = new QWidget;
    auto* g = new QGridLayout(controls);
    g->setContentsMargins(0, 0, 0, 0);
    auto* key = makeEdit(tr("Key (int), e.g. 101"), true);
    auto* value = makeEdit(tr("Value, e.g. LabPuzzle"));
    auto* insert = makeButton(tr("Insert"), "primary");
    auto* search = makeButton(tr("Search"));
    auto* remove = makeButton(tr("Remove"));
    auto* display = makeButton(tr("Display"));
    auto* sample = makeButton(tr("Load collision sample"));
    auto* clear = makeButton(tr("Clear"), "danger");
    g->addWidget(key, 0, 0);
    g->addWidget(value, 0, 1);
    g->addWidget(insert, 1, 0);
    g->addWidget(search, 1, 1);
    g->addWidget(remove, 2, 0);
    g->addWidget(display, 2, 1);
    g->addWidget(sample, 3, 0);
    g->addWidget(clear, 3, 1);

    QWidget* tab = buildTab(hashCanvas, controls, hashUi,
                            complexityTable({{"insert() average", "O(1)"}, {"search() average", "O(1)"},
                                             {"remove() average", "O(1)"}, {"worst case (one chain)", "O(n)"},
                                             {"display()", "O(n + m)"}}));
    setExplanation(hashUi, tr("Buckets are an array of pointers. <b>h(key) = key mod %1</b>. Keys with the same "
                              "bucket are stored in a linked chain (<b>separate chaining</b>). The game stores its "
                              "<b>puzzles (101, 102, 103)</b> and <b>rooms</b> in this class.")
                               .arg(hash.capacity()));

    auto hashText = [this](int k) {
        return tr("h(%1) = %1 mod %2 = %3").arg(k).arg(hash.capacity()).arg(hash.hash(k));
    };

    connect(insert, &QPushButton::clicked, this, [=]() {
        int k = 0;
        std::string v;
        if (!readInt(key, hashUi, k, tr("the key")) || !readText(value, hashUi, v)) return;
        const bool collision = hash.bucketLength(hash.hash(k)) > 0 && !hash.contains(k);
        const bool created = hash.insert(k, v);
        hashCanvas->clearMarks();
        hashCanvas->setHighlightKey(k);
        hashCanvas->setHighlightBucket(static_cast<int>(hash.hash(k)));
        QString msg = created ? tr("Inserted (%1, \"%2\").  %3").arg(k).arg(qs(v), hashText(k))
                              : tr("Key %1 existed - value updated to \"%2\".").arg(k).arg(qs(v));
        if (collision) msg += tr("\nCollision! Added to the front of the bucket's chain.");
        setResult(hashUi, msg, true);
        setExplanation(hashUi, tr("Compute the bucket with the hash function, check the chain for the key "
                                  "(update if found) otherwise link a new entry at the head of the chain. "
                                  "<b>O(1)</b> on average."));
        hashCanvas->refresh();
        updateSizes();
    });
    connect(search, &QPushButton::clicked, this, [=]() {
        int k = 0;
        if (!readInt(key, hashUi, k, tr("the key"))) return;
        const std::string* v = hash.search(k);
        hashCanvas->clearMarks();
        hashCanvas->setHighlightBucket(static_cast<int>(hash.hash(k)));
        if (v) {
            hashCanvas->setHighlightKey(k);
            setResult(hashUi, tr("search(%1) = \"%2\"   (%3)").arg(k).arg(qs(*v), hashText(k)), true);
        } else {
            setResult(hashUi, tr("search(%1): not found. Bucket %2 was scanned.").arg(k).arg(hash.hash(k)), false);
        }
        setExplanation(hashUi, tr("Only ONE bucket is examined - the one given by the hash function - and its "
                                  "short chain is scanned: <b>O(1)</b> average, <b>O(n)</b> if every key collides."));
        hashCanvas->refresh();
    });
    connect(remove, &QPushButton::clicked, this, [=]() {
        int k = 0;
        if (!readInt(key, hashUi, k, tr("the key"))) return;
        hashCanvas->clearMarks();
        hashCanvas->setHighlightBucket(static_cast<int>(hash.hash(k)));
        if (hash.remove(k)) setResult(hashUi, tr("remove(%1): entry deleted from bucket %2.").arg(k).arg(hash.hash(k)), true);
        else setResult(hashUi, tr("remove(%1): key not found.").arg(k), false);
        setExplanation(hashUi, tr("The entry is unlinked from its chain (head, middle or tail of the chain) and "
                                  "deleted: <b>O(1)</b> average."));
        hashCanvas->refresh();
        updateSizes();
    });
    connect(display, &QPushButton::clicked, this, [=]() {
        std::ostringstream out;
        hash.display(out);
        hashCanvas->clearMarks();
        setResult(hashUi, qs(out.str()).trimmed(), true);
        setExplanation(hashUi, tr("display() prints every bucket followed by its chain: <b>O(n + m)</b> "
                                  "(n entries, m buckets)."));
        hashCanvas->refresh();
    });
    connect(sample, &QPushButton::clicked, this, [=]() {
        hash.clear();
        hash.insert(101, "LabCode");
        hash.insert(102, "Cipher");
        hash.insert(103, "Final");
        hash.insert(3, "Three");
        hash.insert(10, "Ten");
        hash.insert(17, "Seventeen");
        hashCanvas->clearMarks();
        hashCanvas->setHighlightBucket(3);
        setResult(hashUi, tr("Loaded 6 keys. 3, 10, 17 and 101 all hash to bucket 3 -> one chain."), true);
        hashCanvas->refresh();
        updateSizes();
    });
    connect(clear, &QPushButton::clicked, this, [=]() {
        hash.clear();
        hashCanvas->clearMarks();
        setResult(hashUi, tr("clear(): every chain deleted, all buckets are NULL."), true);
        hashCanvas->refresh();
        updateSizes();
    });
    return tab;
}

// ============================================================================
//  BINARY (SEARCH) TREE
// ============================================================================
QWidget* VisualizerWindow::buildTreeTab() {
    treeCanvas = new TreeCanvas(&bst);
    auto* controls = new QWidget;
    auto* g = new QGridLayout(controls);
    g->setContentsMargins(0, 0, 0, 0);
    auto* value = makeEdit(tr("Value (int), e.g. 50"), true);
    auto* insert = makeButton(tr("Insert"), "primary");
    auto* search = makeButton(tr("Search"));
    auto* pre = makeButton(tr("Preorder"));
    auto* in = makeButton(tr("Inorder"));
    auto* post = makeButton(tr("Postorder"));
    auto* sample = makeButton(tr("Sample tree"));
    auto* clear = makeButton(tr("Clear"), "danger");
    g->addWidget(value, 0, 0, 1, 2);
    g->addWidget(insert, 1, 0);
    g->addWidget(search, 1, 1);
    g->addWidget(pre, 2, 0);
    g->addWidget(in, 2, 1);
    g->addWidget(post, 3, 0);
    g->addWidget(sample, 3, 1);
    g->addWidget(clear, 4, 0, 1, 2);

    QWidget* tab = buildTab(treeCanvas, controls, treeUi,
                            complexityTable({{"insert() / search()", "O(h)"}, {"balanced tree (h = log n)", "O(log n)"},
                                             {"degenerate tree (h = n)", "O(n)"}, {"pre/in/post-order", "O(n)"},
                                             {"clear()", "O(n)"}}));
    setExplanation(treeUi, tr("A <b>Binary Search Tree</b>: smaller values go LEFT, larger go RIGHT. Nodes are "
                              "allocated manually and traversals are recursive. The game uses the same "
                              "<b>BinaryTree</b> class for its puzzle progression tree 101 &rarr; (102, 103)."));

    auto showOrder = [=](const ds::LinkedList<int>& order, const QString& name, const QString& rule) {
        QMap<int, int> numbers;
        int i = 1;
        order.forEach([&](int v) { numbers[v] = i++; });
        treeCanvas->clearMarks();
        treeCanvas->setOrder(numbers);
        setResult(treeUi, tr("%1: %2").arg(name, joinList(order, QStringLiteral(", "))), true);
        setExplanation(treeUi, tr("%1 visits <b>%2</b> recursively. Badges show the visiting order. Every node is "
                                  "visited once: <b>O(n)</b>.").arg(name, rule));
        treeCanvas->refresh();
    };

    connect(insert, &QPushButton::clicked, this, [=]() {
        int v = 0;
        if (!readInt(value, treeUi, v, tr("the value"))) return;
        ds::LinkedList<int> path;
        bst.searchPath(v, path);
        const bool ok = bst.insert(v);
        treeCanvas->clearMarks();
        QSet<int> marks;
        path.forEach([&](int x) { marks.insert(x); });
        treeCanvas->setHighlighted(marks, v);
        if (ok) setResult(treeUi, tr("insert(%1) done. Compared with: %2").arg(v).arg(path.isEmpty() ? tr("(empty tree -> new root)") : joinList(path, QStringLiteral(" → "))), true);
        else setResult(treeUi, tr("%1 is already in the tree (no duplicates).").arg(v), false);
        setExplanation(treeUi, tr("Start at the root: go left if the value is smaller, right if larger, until "
                                  "an empty child is found. Cost = height: <b>O(h)</b>."));
        value->clear();
        treeCanvas->refresh();
        updateSizes();
    });
    connect(value, &QLineEdit::returnPressed, insert, &QPushButton::click);
    connect(search, &QPushButton::clicked, this, [=]() {
        int v = 0;
        if (!readInt(value, treeUi, v, tr("the value"))) return;
        ds::LinkedList<int> path;
        const bool found = bst.searchPath(v, path);
        QSet<int> marks;
        path.forEach([&](int x) { marks.insert(x); });
        treeCanvas->clearMarks();
        treeCanvas->setHighlighted(marks, found ? v : INT_MIN);
        if (found) setResult(treeUi, tr("search(%1) = FOUND. Path: %2").arg(v).arg(joinList(path, QStringLiteral(" → "))), true);
        else setResult(treeUi, tr("search(%1) = NOT FOUND. Visited: %2").arg(v).arg(path.isEmpty() ? tr("nothing (empty)") : joinList(path, QStringLiteral(" → "))), false);
        setExplanation(treeUi, tr("At each node only one branch is followed, so at most <b>h</b> nodes are "
                                  "compared: <b>O(h)</b>."));
        treeCanvas->refresh();
    });
    connect(pre, &QPushButton::clicked, this, [=]() {
        if (bst.isEmpty()) { setResult(treeUi, tr("The tree is empty."), false); return; }
        ds::LinkedList<int> out;
        bst.preorder(out);
        showOrder(out, tr("Preorder"), tr("Root → Left → Right"));
    });
    connect(in, &QPushButton::clicked, this, [=]() {
        if (bst.isEmpty()) { setResult(treeUi, tr("The tree is empty."), false); return; }
        ds::LinkedList<int> out;
        bst.inorder(out);
        showOrder(out, tr("Inorder"), tr("Left → Root → Right (sorted order for a BST)"));
    });
    connect(post, &QPushButton::clicked, this, [=]() {
        if (bst.isEmpty()) { setResult(treeUi, tr("The tree is empty."), false); return; }
        ds::LinkedList<int> out;
        bst.postorder(out);
        showOrder(out, tr("Postorder"), tr("Left → Right → Root"));
    });
    connect(sample, &QPushButton::clicked, this, [=]() {
        bst.clear();
        for (int v : {50, 30, 70, 20, 40, 60, 80, 35, 65}) bst.insert(v);
        treeCanvas->clearMarks();
        setResult(treeUi, tr("Inserted 50, 30, 70, 20, 40, 60, 80, 35, 65."), true);
        treeCanvas->refresh();
        updateSizes();
    });
    connect(clear, &QPushButton::clicked, this, [=]() {
        bst.clear();
        treeCanvas->clearMarks();
        setResult(treeUi, tr("clear(): every node deleted (post-order), root = NULL."), true);
        treeCanvas->refresh();
        updateSizes();
    });
    return tab;
}

// ============================================================================
//  GRAPH
// ============================================================================
QWidget* VisualizerWindow::buildGraphTab() {
    graphCanvas = new GraphCanvas(&graph);
    auto* controls = new QWidget;
    auto* g = new QGridLayout(controls);
    g->setContentsMargins(0, 0, 0, 0);
    auto* vertex = makeEdit(tr("Vertex id"), true);
    auto* addVertex = makeButton(tr("Add Vertex"), "primary");
    auto* from = makeEdit(tr("From"), true);
    auto* to = makeEdit(tr("To"), true);
    auto* addEdge = makeButton(tr("Add Edge"), "primary");
    auto* start = makeEdit(tr("BFS start"), true);
    auto* goal = makeEdit(tr("Goal (optional)"), true);
    auto* bfs = makeButton(tr("Run BFS"));
    auto* display = makeButton(tr("Display Graph"));
    auto* sample = makeButton(tr("Load room map"));
    auto* clear = makeButton(tr("Clear"), "danger");
    g->addWidget(vertex, 0, 0);
    g->addWidget(addVertex, 0, 1);
    g->addWidget(from, 1, 0);
    g->addWidget(to, 1, 1);
    g->addWidget(addEdge, 2, 0, 1, 2);
    g->addWidget(start, 3, 0);
    g->addWidget(goal, 3, 1);
    g->addWidget(bfs, 4, 0);
    g->addWidget(display, 4, 1);
    g->addWidget(sample, 5, 0);
    g->addWidget(clear, 5, 1);

    QWidget* tab = buildTab(graphCanvas, controls, graphUi,
                            complexityTable({{"addVertex()", "O(V)"}, {"addEdge() / isConnected()", "O(V)"},
                                             {"BFS (adjacency matrix)", "O(V²)"}, {"Space (matrix)", "O(V²)"}}));
    setExplanation(graphUi, tr("An undirected <b>Graph</b> stored as a %1 x %1 <b>adjacency matrix</b>. "
                               "<b>BFS</b> uses our own <b>Queue</b> class. The game uses this class for the "
                               "physical room map and to find the shortest route.")
                                .arg(ds::Graph::MAX_VERTICES));

    connect(addVertex, &QPushButton::clicked, this, [=]() {
        int id = 0;
        if (!readInt(vertex, graphUi, id, tr("the vertex id"))) return;
        graphCanvas->clearMarks();
        if (graph.hasVertex(id)) setResult(graphUi, tr("Vertex %1 already exists.").arg(id), false);
        else if (!graph.addVertex(id)) setResult(graphUi, tr("The graph is full (max %1 vertices).").arg(ds::Graph::MAX_VERTICES), false);
        else setResult(graphUi, tr("addVertex(%1) done.").arg(id), true);
        vertex->clear();
        graphCanvas->refresh();
        updateSizes();
    });
    connect(addEdge, &QPushButton::clicked, this, [=]() {
        int a = 0, b = 0;
        if (!readInt(from, graphUi, a, tr("'From'")) || !readInt(to, graphUi, b, tr("'To'"))) return;
        graphCanvas->clearMarks();
        if (!graph.hasVertex(a) || !graph.hasVertex(b)) setResult(graphUi, tr("Both vertices must exist first."), false);
        else if (a == b) setResult(graphUi, tr("Self-loops are not allowed."), false);
        else if (!graph.addEdge(a, b)) setResult(graphUi, tr("Edge %1 - %2 already exists.").arg(a).arg(b), false);
        else setResult(graphUi, tr("addEdge(%1, %2): matrix[%1][%2] = matrix[%2][%1] = 1").arg(a).arg(b), true);
        setExplanation(graphUi, tr("An undirected edge sets two symmetric cells of the adjacency matrix. "
                                   "isConnected(a, b) just reads one cell."));
        graphCanvas->refresh();
        updateSizes();
    });
    connect(bfs, &QPushButton::clicked, this, [=]() {
        int s = 0;
        if (!readInt(start, graphUi, s, tr("the BFS start"))) return;
        if (!graph.hasVertex(s)) {
            setResult(graphUi, tr("Vertex %1 does not exist.").arg(s), false);
            return;
        }
        ds::LinkedList<int> order;
        graph.BFS(s, order);
        QMap<int, int> numbers;
        int i = 1;
        order.forEach([&](int v) { numbers[v] = i++; });
        graphCanvas->clearMarks();
        graphCanvas->setOrder(numbers);
        QString msg = tr("BFS order from %1: %2").arg(s).arg(joinList(order, QStringLiteral(" → ")));

        if (!goal->text().trimmed().isEmpty()) {
            int t = 0;
            if (!readInt(goal, graphUi, t, tr("the goal"))) return;
            ds::LinkedList<int> path;
            if (graph.shortestPath(s, t, path)) {
                QList<int> ids;
                path.forEach([&ids](int v) { ids << v; });
                graphCanvas->setPath(ids);
                msg += tr("\nShortest path to %1: %2 (%3 edges)").arg(t).arg(joinList(path, QStringLiteral(" → "))).arg(ids.size() - 1);
            } else {
                msg += tr("\nVertex %1 is NOT reachable from %2 (disconnected).").arg(t).arg(s);
            }
        }
        setResult(graphUi, msg, true);
        setExplanation(graphUi, tr("BFS enqueues the start, then repeatedly dequeues a vertex and enqueues all "
                                   "unvisited neighbours (scanning its matrix row). A parent array lets us "
                                   "rebuild the shortest path. Cost: <b>O(V²)</b>."));
        graphCanvas->refresh();
    });
    connect(display, &QPushButton::clicked, this, [=]() {
        std::ostringstream out;
        graph.display(out);
        graphCanvas->clearMarks();
        if (graph.isEmpty()) setResult(graphUi, tr("The graph is empty."), false);
        else {
            setResult(graphUi, tr("Adjacency matrix:\n%1").arg(qs(out.str())), true);
            graphUi.result->setStyleSheet(QStringLiteral("color:#34d399;font-family:Consolas,'DejaVu Sans Mono',monospace;"));
        }
        graphCanvas->refresh();
    });
    connect(sample, &QPushButton::clicked, this, [=]() {
        graph.clear();
        graph.addVertex(1, "Laboratory");
        graph.addVertex(2, "Archive");
        graph.addVertex(3, "Control Room");
        graph.addVertex(4, "Storage");
        graph.addVertex(5, "Isolated");
        graph.addEdge(1, 2);
        graph.addEdge(2, 3);
        graph.addEdge(1, 4);
        graph.addEdge(4, 3);
        graphCanvas->clearMarks();
        setResult(graphUi, tr("Loaded the game's room map (+ vertex 5 with no edges). Try BFS from 1 to 3, "
                              "then from 1 to 5."), true);
        graphCanvas->refresh();
        updateSizes();
    });
    connect(clear, &QPushButton::clicked, this, [=]() {
        graph.clear();
        graphCanvas->clearMarks();
        setResult(graphUi, tr("clear(): all vertices and edges removed."), true);
        graphCanvas->refresh();
        updateSizes();
    });
    return tab;
}
