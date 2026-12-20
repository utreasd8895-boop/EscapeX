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
#include "SortingWidget.h"
#include "Tr.h"

namespace {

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
VisualizerWindow::VisualizerWindow(VisualizerModel* model, QWidget* parent)
    : QWidget(parent), stack(model->stack), queue(model->queue), list(model->list), hash(model->hash),
      bst(model->bst), graph(model->graph) {
    setObjectName(QStringLiteral("page"));
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(18, 14, 18, 18);
    root->setSpacing(12);

    auto* top = new QHBoxLayout;
    auto* back = makeButton(T("vis.001"));
    connect(back, &QPushButton::clicked, this, &VisualizerWindow::backRequested);
    auto* title = new QLabel(QStringLiteral("<span style='color:#e2e8f0;font-size:20px;font-weight:800;'>%1</span>"
                                            "<span style='color:#94a3b8;'>&nbsp;&nbsp;%2</span>")
                                 .arg(T("lab.title"), T("lab.subtitle")));
    top->addWidget(back);
    top->addSpacing(12);
    top->addWidget(title, 1);
    root->addLayout(top);

    tabs = new QTabWidget;
    tabs->addTab(buildStackTab(), T("vis.002"));
    tabs->addTab(buildQueueTab(), T("vis.003"));
    tabs->addTab(buildListTab(), T("vis.004"));
    tabs->addTab(buildHashTab(), T("vis.005"));
    tabs->addTab(buildTreeTab(), T("vis.006"));
    tabs->addTab(buildGraphTab(), T("vis.007"));
    tabs->addTab(buildSortingTab(), T("lab.sortingTab"));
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

    v->addWidget(sectionLabel(T("vis.008")));
    v->addWidget(controls);

    ui.sizeInfo = new QLabel;
    ui.sizeInfo->setObjectName(QStringLiteral("muted"));
    v->addWidget(ui.sizeInfo);

    v->addWidget(sectionLabel(T("vis.009")));
    auto* resultCard = new QFrame;
    resultCard->setObjectName(QStringLiteral("card"));
    auto* rc = new QVBoxLayout(resultCard);
    rc->setContentsMargins(12, 10, 12, 10);
    ui.result = new QLabel(T("vis.010"));
    ui.result->setWordWrap(true);
    ui.result->setTextInteractionFlags(Qt::TextSelectableByMouse);
    rc->addWidget(ui.result);
    v->addWidget(resultCard);

    v->addWidget(sectionLabel(T("vis.011")));
    ui.explanation = new QLabel;
    ui.explanation->setWordWrap(true);
    ui.explanation->setTextFormat(Qt::RichText);
    ui.explanation->setObjectName(QStringLiteral("muted"));
    v->addWidget(ui.explanation);

    v->addWidget(sectionLabel(T("vis.012")));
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
        setResult(ui, T("vis.013"), false);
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
        setResult(ui, T("vis.014").arg(fieldName), false);
        edit->setFocus();
        return false;
    }
    out = v;
    return true;
}

void VisualizerWindow::updateSizes() {
    stackUi.sizeInfo->setText(T("vis.015").arg(stack.size()).arg(stack.isEmpty() ? "true" : "false"));
    queueUi.sizeInfo->setText(T("vis.015").arg(queue.size()).arg(queue.isEmpty() ? "true" : "false"));
    listUi.sizeInfo->setText(T("vis.015").arg(list.size()).arg(list.isEmpty() ? "true" : "false"));
    hashUi.sizeInfo->setText(T("vis.016")
                                 .arg(hash.size())
                                 .arg(hash.capacity())
                                 .arg(hash.loadFactor(), 0, 'f', 2));
    treeUi.sizeInfo->setText(T("vis.017").arg(bst.size()).arg(bst.height()));
    graphUi.sizeInfo->setText(T("vis.018")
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
    auto* value = makeEdit(T("vis.019"));
    auto* push = makeButton(T("vis.020"), "primary");
    auto* pop = makeButton(T("vis.021"));
    auto* peek = makeButton(T("vis.022"));
    auto* clear = makeButton(T("vis.023"), "danger");
    g->addWidget(value, 0, 0, 1, 2);
    g->addWidget(push, 1, 0);
    g->addWidget(pop, 1, 1);
    g->addWidget(peek, 2, 0);
    g->addWidget(clear, 2, 1);

    QWidget* tab = buildTab(stackCanvas, controls, stackUi,
                            complexityTable({{"push()", "O(1)"}, {"pop()", "O(1)"}, {"peek()", "O(1)"},
                                             {"clear()", "O(n)"}, {"Space", "O(n)"}}));
    setExplanation(stackUi, T("vis.024"));

    connect(push, &QPushButton::clicked, this, [=]() {
        std::string v;
        if (!readText(value, stackUi, v)) return;
        stack.push(v);
        value->clear();
        stackCanvas->setHighlightTop(true);
        setResult(stackUi, T("vis.025").arg(qs(v)), true);
        setExplanation(stackUi, T("vis.026"));
        stackCanvas->refresh();
        updateSizes();
    });
    connect(value, &QLineEdit::returnPressed, push, &QPushButton::click);
    connect(pop, &QPushButton::clicked, this, [=]() {
        if (stack.isEmpty()) {
            setResult(stackUi, T("vis.027"), false);
            return;
        }
        const std::string v = stack.pop();
        stackCanvas->setHighlightTop(false);
        setResult(stackUi, T("vis.028").arg(qs(v)), true);
        setExplanation(stackUi, T("vis.029"));
        stackCanvas->refresh();
        updateSizes();
    });
    connect(peek, &QPushButton::clicked, this, [=]() {
        if (stack.isEmpty()) {
            setResult(stackUi, T("vis.030"), false);
            return;
        }
        stackCanvas->setHighlightTop(true);
        setResult(stackUi, T("vis.031").arg(qs(stack.peek())), true);
        setExplanation(stackUi, T("vis.032"));
        stackCanvas->refresh();
    });
    connect(clear, &QPushButton::clicked, this, [=]() {
        stack.clear();
        setResult(stackUi, T("vis.033"), true);
        setExplanation(stackUi, T("vis.034"));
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
    auto* value = makeEdit(T("vis.035"));
    auto* enq = makeButton(T("vis.036"), "primary");
    auto* deq = makeButton(T("vis.037"));
    auto* front = makeButton(T("vis.038"));
    auto* clear = makeButton(T("vis.023"), "danger");
    g->addWidget(value, 0, 0, 1, 2);
    g->addWidget(enq, 1, 0);
    g->addWidget(deq, 1, 1);
    g->addWidget(front, 2, 0);
    g->addWidget(clear, 2, 1);

    QWidget* tab = buildTab(queueCanvas, controls, queueUi,
                            complexityTable({{"enqueue()", "O(1)"}, {"dequeue()", "O(1)"}, {"front()", "O(1)"},
                                             {"clear()", "O(n)"}, {"Space", "O(n)"}}));
    setExplanation(queueUi, T("vis.039"));

    connect(enq, &QPushButton::clicked, this, [=]() {
        std::string v;
        if (!readText(value, queueUi, v)) return;
        queue.enqueue(v);
        value->clear();
        queueCanvas->setHighlightFront(false);
        queueCanvas->setHighlightRear(true);
        setResult(queueUi, T("vis.040").arg(qs(v)), true);
        setExplanation(queueUi, T("vis.041"));
        queueCanvas->refresh();
        updateSizes();
    });
    connect(value, &QLineEdit::returnPressed, enq, &QPushButton::click);
    connect(deq, &QPushButton::clicked, this, [=]() {
        if (queue.isEmpty()) {
            setResult(queueUi, T("vis.042"), false);
            return;
        }
        const std::string v = queue.dequeue();
        queueCanvas->setHighlightRear(false);
        queueCanvas->setHighlightFront(true);
        setResult(queueUi, T("vis.043").arg(qs(v)), true);
        setExplanation(queueUi, T("vis.044"));
        queueCanvas->refresh();
        updateSizes();
    });
    connect(front, &QPushButton::clicked, this, [=]() {
        if (queue.isEmpty()) {
            setResult(queueUi, T("vis.045"), false);
            return;
        }
        queueCanvas->setHighlightRear(false);
        queueCanvas->setHighlightFront(true);
        setResult(queueUi, T("vis.046").arg(qs(queue.front())), true);
        setExplanation(queueUi, T("vis.047"));
        queueCanvas->refresh();
    });
    connect(clear, &QPushButton::clicked, this, [=]() {
        queue.clear();
        setResult(queueUi, T("vis.048"), true);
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
    auto* value = makeEdit(T("vis.049"));
    auto* where = new QComboBox;
    where->addItems({T("vis.050"), T("vis.051")});
    auto* insert = makeButton(T("vis.052"), "primary");
    auto* del = makeButton(T("vis.053"));
    auto* search = makeButton(T("vis.054"));
    auto* traverse = makeButton(T("vis.055"));
    auto* clear = makeButton(T("vis.023"), "danger");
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
    setExplanation(listUi, T("vis.056"));

    connect(insert, &QPushButton::clicked, this, [=]() {
        std::string v;
        if (!readText(value, listUi, v)) return;
        const bool atEnd = where->currentIndex() == 0;
        if (atEnd) list.insertAtEnd(v);
        else list.insertAtBeginning(v);
        value->clear();
        listCanvas->clearMarks();
        listCanvas->setFoundIndex(atEnd ? static_cast<int>(list.size()) - 1 : 0);
        setResult(listUi, atEnd ? T("vis.057").arg(qs(v))
                                : T("vis.058").arg(qs(v)), true);
        setExplanation(listUi, atEnd ? T("vis.059")
                                     : T("vis.060"));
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
            setResult(listUi, T("vis.061").arg(qs(v)), false);
        } else {
            const QString where2 = index == 0 ? T("vis.062") : (index == static_cast<int>(list.size()) ? T("vis.063") : T("vis.064"));
            setResult(listUi, T("vis.065").arg(qs(v), where2).arg(index), true);
        }
        setExplanation(listUi, T("vis.066"));
        listCanvas->refresh();
        updateSizes();
    });
    connect(search, &QPushButton::clicked, this, [=]() {
        std::string v;
        if (!readText(value, listUi, v)) return;
        const int index = list.search(v);
        listCanvas->clearMarks();
        listCanvas->setFoundIndex(index);
        if (index >= 0) setResult(listUi, T("vis.067").arg(qs(v)).arg(index), true);
        else setResult(listUi, T("vis.068").arg(qs(v)), false);
        setExplanation(listUi, T("vis.069"));
        listCanvas->refresh();
    });
    connect(traverse, &QPushButton::clicked, this, [=]() {
        if (list.isEmpty()) {
            setResult(listUi, T("vis.070"), false);
            return;
        }
        std::ostringstream out;
        list.display(out);
        listCanvas->clearMarks();
        listCanvas->setTraversal(true);
        setResult(listUi, T("vis.071").arg(qs(out.str())), true);
        setExplanation(listUi, T("vis.072"));
        listCanvas->refresh();
    });
    connect(clear, &QPushButton::clicked, this, [=]() {
        list.clear();
        listCanvas->clearMarks();
        setResult(listUi, T("vis.073"), true);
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
    auto* key = makeEdit(T("vis.074"), true);
    auto* value = makeEdit(T("vis.075"));
    auto* insert = makeButton(T("vis.052"), "primary");
    auto* search = makeButton(T("vis.054"));
    auto* remove = makeButton(T("vis.076"));
    auto* display = makeButton(T("vis.077"));
    auto* sample = makeButton(T("vis.078"));
    auto* clear = makeButton(T("vis.023"), "danger");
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
    setExplanation(hashUi, T("vis.079")
                               .arg(hash.capacity()));

    auto hashText = [this](int k) {
        return T("vis.080").arg(k).arg(hash.capacity()).arg(hash.hash(k));
    };

    connect(insert, &QPushButton::clicked, this, [=]() {
        int k = 0;
        std::string v;
        if (!readInt(key, hashUi, k, T("vis.081")) || !readText(value, hashUi, v)) return;
        const bool collision = hash.bucketLength(hash.hash(k)) > 0 && !hash.contains(k);
        const bool created = hash.insert(k, v);
        hashCanvas->clearMarks();
        hashCanvas->setHighlightKey(k);
        hashCanvas->setHighlightBucket(static_cast<int>(hash.hash(k)));
        QString msg = created ? T("vis.082").arg(k).arg(qs(v), hashText(k))
                              : T("vis.083").arg(k).arg(qs(v));
        if (collision) msg += T("vis.084");
        setResult(hashUi, msg, true);
        setExplanation(hashUi, T("vis.085"));
        hashCanvas->refresh();
        updateSizes();
    });
    connect(search, &QPushButton::clicked, this, [=]() {
        int k = 0;
        if (!readInt(key, hashUi, k, T("vis.081"))) return;
        const std::string* v = hash.search(k);
        hashCanvas->clearMarks();
        hashCanvas->setHighlightBucket(static_cast<int>(hash.hash(k)));
        if (v) {
            hashCanvas->setHighlightKey(k);
            setResult(hashUi, T("vis.086").arg(k).arg(qs(*v), hashText(k)), true);
        } else {
            setResult(hashUi, T("vis.087").arg(k).arg(hash.hash(k)), false);
        }
        setExplanation(hashUi, T("vis.088"));
        hashCanvas->refresh();
    });
    connect(remove, &QPushButton::clicked, this, [=]() {
        int k = 0;
        if (!readInt(key, hashUi, k, T("vis.081"))) return;
        hashCanvas->clearMarks();
        hashCanvas->setHighlightBucket(static_cast<int>(hash.hash(k)));
        if (hash.remove(k)) setResult(hashUi, T("vis.089").arg(k).arg(hash.hash(k)), true);
        else setResult(hashUi, T("vis.090").arg(k), false);
        setExplanation(hashUi, T("vis.091"));
        hashCanvas->refresh();
        updateSizes();
    });
    connect(display, &QPushButton::clicked, this, [=]() {
        std::ostringstream out;
        hash.display(out);
        hashCanvas->clearMarks();
        setResult(hashUi, qs(out.str()).trimmed(), true);
        setExplanation(hashUi, T("vis.092"));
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
        setResult(hashUi, T("vis.093"), true);
        hashCanvas->refresh();
        updateSizes();
    });
    connect(clear, &QPushButton::clicked, this, [=]() {
        hash.clear();
        hashCanvas->clearMarks();
        setResult(hashUi, T("vis.094"), true);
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
    auto* value = makeEdit(T("vis.095"), true);
    auto* insert = makeButton(T("vis.052"), "primary");
    auto* search = makeButton(T("vis.054"));
    auto* pre = makeButton(T("vis.096"));
    auto* in = makeButton(T("vis.097"));
    auto* post = makeButton(T("vis.098"));
    auto* sample = makeButton(T("vis.099"));
    auto* clear = makeButton(T("vis.023"), "danger");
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
    setExplanation(treeUi, T("vis.100"));

    auto showOrder = [=](const ds::LinkedList<int>& order, const QString& name, const QString& rule) {
        QMap<int, int> numbers;
        int i = 1;
        order.forEach([&](int v) { numbers[v] = i++; });
        treeCanvas->clearMarks();
        treeCanvas->setOrder(numbers);
        setResult(treeUi, T("vis.101").arg(name, joinList(order, QStringLiteral(", "))), true);
        setExplanation(treeUi, T("vis.102").arg(name, rule));
        treeCanvas->refresh();
    };

    connect(insert, &QPushButton::clicked, this, [=]() {
        int v = 0;
        if (!readInt(value, treeUi, v, T("vis.103"))) return;
        ds::LinkedList<int> path;
        bst.searchPath(v, path);
        const bool ok = bst.insert(v);
        treeCanvas->clearMarks();
        QSet<int> marks;
        path.forEach([&](int x) { marks.insert(x); });
        treeCanvas->setHighlighted(marks, v);
        if (ok) setResult(treeUi, T("vis.104").arg(v).arg(path.isEmpty() ? T("vis.105") : joinList(path, QStringLiteral(" → "))), true);
        else setResult(treeUi, T("vis.106").arg(v), false);
        setExplanation(treeUi, T("vis.107"));
        value->clear();
        treeCanvas->refresh();
        updateSizes();
    });
    connect(value, &QLineEdit::returnPressed, insert, &QPushButton::click);
    connect(search, &QPushButton::clicked, this, [=]() {
        int v = 0;
        if (!readInt(value, treeUi, v, T("vis.103"))) return;
        ds::LinkedList<int> path;
        const bool found = bst.searchPath(v, path);
        QSet<int> marks;
        path.forEach([&](int x) { marks.insert(x); });
        treeCanvas->clearMarks();
        treeCanvas->setHighlighted(marks, found ? v : INT_MIN);
        if (found) setResult(treeUi, T("vis.108").arg(v).arg(joinList(path, QStringLiteral(" → "))), true);
        else setResult(treeUi, T("vis.109").arg(v).arg(path.isEmpty() ? T("vis.110") : joinList(path, QStringLiteral(" → "))), false);
        setExplanation(treeUi, T("vis.111"));
        treeCanvas->refresh();
    });
    connect(pre, &QPushButton::clicked, this, [=]() {
        if (bst.isEmpty()) { setResult(treeUi, T("vis.112"), false); return; }
        ds::LinkedList<int> out;
        bst.preorder(out);
        showOrder(out, T("vis.096"), T("vis.113"));
    });
    connect(in, &QPushButton::clicked, this, [=]() {
        if (bst.isEmpty()) { setResult(treeUi, T("vis.112"), false); return; }
        ds::LinkedList<int> out;
        bst.inorder(out);
        showOrder(out, T("vis.097"), T("vis.114"));
    });
    connect(post, &QPushButton::clicked, this, [=]() {
        if (bst.isEmpty()) { setResult(treeUi, T("vis.112"), false); return; }
        ds::LinkedList<int> out;
        bst.postorder(out);
        showOrder(out, T("vis.098"), T("vis.115"));
    });
    connect(sample, &QPushButton::clicked, this, [=]() {
        bst.clear();
        for (int v : {50, 30, 70, 20, 40, 60, 80, 35, 65}) bst.insert(v);
        treeCanvas->clearMarks();
        setResult(treeUi, T("vis.116"), true);
        treeCanvas->refresh();
        updateSizes();
    });
    connect(clear, &QPushButton::clicked, this, [=]() {
        bst.clear();
        treeCanvas->clearMarks();
        setResult(treeUi, T("vis.117"), true);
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
    auto* vertex = makeEdit(T("vis.118"), true);
    auto* addVertex = makeButton(T("vis.119"), "primary");
    auto* from = makeEdit(T("vis.120"), true);
    auto* to = makeEdit(T("vis.121"), true);
    auto* addEdge = makeButton(T("vis.122"), "primary");
    auto* start = makeEdit(T("vis.123"), true);
    auto* goal = makeEdit(T("vis.124"), true);
    auto* bfs = makeButton(T("vis.125"));
    auto* display = makeButton(T("vis.126"));
    auto* sample = makeButton(T("vis.127"));
    auto* clear = makeButton(T("vis.023"), "danger");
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
    setExplanation(graphUi, T("vis.128")
                                .arg(ds::Graph::MAX_VERTICES));

    connect(addVertex, &QPushButton::clicked, this, [=]() {
        int id = 0;
        if (!readInt(vertex, graphUi, id, T("vis.129"))) return;
        graphCanvas->clearMarks();
        if (graph.hasVertex(id)) setResult(graphUi, T("vis.130").arg(id), false);
        else if (!graph.addVertex(id)) setResult(graphUi, T("vis.131").arg(ds::Graph::MAX_VERTICES), false);
        else setResult(graphUi, T("vis.132").arg(id), true);
        vertex->clear();
        graphCanvas->refresh();
        updateSizes();
    });
    connect(addEdge, &QPushButton::clicked, this, [=]() {
        int a = 0, b = 0;
        if (!readInt(from, graphUi, a, T("vis.133")) || !readInt(to, graphUi, b, T("vis.134"))) return;
        graphCanvas->clearMarks();
        if (!graph.hasVertex(a) || !graph.hasVertex(b)) setResult(graphUi, T("vis.135"), false);
        else if (a == b) setResult(graphUi, T("vis.136"), false);
        else if (!graph.addEdge(a, b)) setResult(graphUi, T("vis.137").arg(a).arg(b), false);
        else setResult(graphUi, T("vis.138").arg(a).arg(b), true);
        setExplanation(graphUi, T("vis.139"));
        graphCanvas->refresh();
        updateSizes();
    });
    connect(bfs, &QPushButton::clicked, this, [=]() {
        int s = 0;
        if (!readInt(start, graphUi, s, T("vis.140"))) return;
        if (!graph.hasVertex(s)) {
            setResult(graphUi, T("vis.141").arg(s), false);
            return;
        }
        ds::LinkedList<int> order;
        graph.BFS(s, order);
        QMap<int, int> numbers;
        int i = 1;
        order.forEach([&](int v) { numbers[v] = i++; });
        graphCanvas->clearMarks();
        graphCanvas->setOrder(numbers);
        QString msg = T("vis.142").arg(s).arg(joinList(order, QStringLiteral(" → ")));

        if (!goal->text().trimmed().isEmpty()) {
            int t = 0;
            if (!readInt(goal, graphUi, t, T("vis.143"))) return;
            ds::LinkedList<int> path;
            if (graph.shortestPath(s, t, path)) {
                QList<int> ids;
                path.forEach([&ids](int v) { ids << v; });
                graphCanvas->setPath(ids);
                msg += T("vis.144").arg(t).arg(joinList(path, QStringLiteral(" → "))).arg(ids.size() - 1);
            } else {
                msg += T("vis.145").arg(t).arg(s);
            }
        }
        setResult(graphUi, msg, true);
        setExplanation(graphUi, T("vis.146"));
        graphCanvas->refresh();
    });
    connect(display, &QPushButton::clicked, this, [=]() {
        std::ostringstream out;
        graph.display(out);
        graphCanvas->clearMarks();
        if (graph.isEmpty()) setResult(graphUi, T("vis.147"), false);
        else {
            setResult(graphUi, T("vis.148").arg(qs(out.str())), true);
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
        setResult(graphUi, T("vis.149"), true);
        graphCanvas->refresh();
        updateSizes();
    });
    connect(clear, &QPushButton::clicked, this, [=]() {
        graph.clear();
        graphCanvas->clearMarks();
        setResult(graphUi, T("vis.150"), true);
        graphCanvas->refresh();
        updateSizes();
    });
    return tab;
}

// ============================================================================
//  SORTING (Bubble / Insertion / Merge / Quick)
// ============================================================================
QWidget* VisualizerWindow::buildSortingTab() {
    auto* page = new QWidget;
    auto* v = new QVBoxLayout(page);
    v->setContentsMargins(14, 14, 14, 14);
    v->setSpacing(10);
    auto* intro = new QLabel(T("lab.sortingIntro"));
    intro->setWordWrap(true);
    intro->setObjectName(QStringLiteral("muted"));
    v->addWidget(intro);
    sorter = new SortingWidget(SortingWidget::Mode::Lab);
    v->addWidget(sorter, 1);
    return page;
}
