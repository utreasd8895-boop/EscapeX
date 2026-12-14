#include "DsCanvas.h"

#include <QPainter>
#include <QPainterPath>
#include <QtMath>

#include "Theme.h"

namespace {
constexpr int kMargin = 36;

QString qs(const std::string& s) { return QString::fromStdString(s); }

QString elide(const QString& text, int maxChars) {
    return text.size() <= maxChars ? text : text.left(maxChars - 1) + QChar(0x2026);
}
} // namespace

// ============================================================================
//  DsCanvas base
// ============================================================================
DsCanvas::DsCanvas(QWidget* parent) : QWidget(parent) {
    setMinimumSize(320, 260);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
}

void DsCanvas::refresh() {
    const QSize s = contentSize().expandedTo(QSize(320, 260));
    setMinimumSize(s);
    updateGeometry();
    update();
}

QSize DsCanvas::sizeHint() const { return contentSize().expandedTo(QSize(480, 360)); }

void DsCanvas::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);

    // background + blueprint grid
    p.fillRect(rect(), theme::panel());
    p.setPen(QPen(theme::grid(), 1));
    for (int x = 0; x < width(); x += 28) p.drawLine(x, 0, x, height());
    for (int y = 0; y < height(); y += 28) p.drawLine(0, y, width(), y);

    if (isEmptyStructure()) {
        p.setPen(theme::muted());
        QFont f = font();
        f.setPointSizeF(f.pointSizeF() + 2);
        p.setFont(f);
        p.drawText(rect(), Qt::AlignCenter, emptyMessage());
        return;
    }

    // centre the drawing when the widget is larger than the content
    const QSize c = contentSize();
    const qreal dx = qMax(0, (width() - c.width()) / 2);
    const qreal dy = qMax(0, (height() - c.height()) / 2);
    p.translate(dx, dy);
    paintContent(p);
}

QColor DsCanvas::styleColor(NodeStyle style) {
    switch (style) {
    case NodeStyle::Highlight: return theme::cyan();
    case NodeStyle::Accent: return theme::purple();
    case NodeStyle::Found: return theme::green();
    case NodeStyle::Normal: break;
    }
    return theme::blue();
}

void DsCanvas::drawNode(QPainter& p, const QRectF& r, const QString& text, NodeStyle style) {
    const QColor c = styleColor(style);
    QColor fill = c;
    fill.setAlpha(style == NodeStyle::Normal ? 40 : 80);

    if (style != NodeStyle::Normal) {           // soft glow
        QColor glow = c;
        glow.setAlpha(50);
        p.setPen(Qt::NoPen);
        p.setBrush(glow);
        p.drawRoundedRect(r.adjusted(-4, -4, 4, 4), 12, 12);
    }
    p.setPen(QPen(c, 2));
    p.setBrush(fill);
    p.drawRoundedRect(r, 9, 9);
    p.setPen(theme::text());
    QFont f = p.font();
    f.setBold(true);
    p.setFont(f);
    p.drawText(r, Qt::AlignCenter, text);
    f.setBold(false);
    p.setFont(f);
}

void DsCanvas::drawArrow(QPainter& p, const QPointF& from, const QPointF& to, const QColor& color) {
    p.setPen(QPen(color, 2));
    p.drawLine(from, to);
    const qreal angle = qAtan2(to.y() - from.y(), to.x() - from.x());
    const qreal size = 9;
    QPainterPath head;
    head.moveTo(to);
    head.lineTo(to - QPointF(size * qCos(angle - 0.45), size * qSin(angle - 0.45)));
    head.lineTo(to - QPointF(size * qCos(angle + 0.45), size * qSin(angle + 0.45)));
    head.closeSubpath();
    p.setPen(Qt::NoPen);
    p.setBrush(color);
    p.drawPath(head);
}

void DsCanvas::drawTag(QPainter& p, const QPointF& center, const QString& text, const QColor& color) {
    QFont f = p.font();
    f.setBold(true);
    f.setPointSizeF(qMax(7.0, f.pointSizeF() - 1));
    p.setFont(f);
    const QFontMetrics fm(f);
    const qreal w = fm.horizontalAdvance(text) + 14;
    const QRectF r(center.x() - w / 2, center.y() - 10, w, 20);
    QColor fill = color;
    fill.setAlpha(60);
    p.setPen(QPen(color, 1.5));
    p.setBrush(fill);
    p.drawRoundedRect(r, 10, 10);
    p.setPen(color.lighter(130));
    p.drawText(r, Qt::AlignCenter, text);
    f.setBold(false);
    p.setFont(QFont());
}

// ============================================================================
//  Stack: vertical, TOP at the top
// ============================================================================
StackCanvas::StackCanvas(const ds::Stack<std::string>* s, QWidget* parent) : DsCanvas(parent), stack(s) {}

QSize StackCanvas::contentSize() const {
    const int n = static_cast<int>(stack->size());
    return QSize(2 * kMargin + 300, 2 * kMargin + n * 64 + 40);
}

void StackCanvas::paintContent(QPainter& p) {
    const qreal x = kMargin + 110;
    qreal y = kMargin;
    const qreal w = 170, h = 46, gap = 18;
    int index = 0;
    const int n = static_cast<int>(stack->size());
    stack->forEach([&](const std::string& value) {
        const QRectF r(x, y, w, h);
        const bool isTop = index == 0;
        drawNode(p, r, elide(qs(value), 16), isTop && highlightTop ? NodeStyle::Highlight
                                             : isTop ? NodeStyle::Accent : NodeStyle::Normal);
        if (isTop) {
            drawTag(p, QPointF(x - 60, y + h / 2), QStringLiteral("TOP"), theme::cyan());
            drawArrow(p, QPointF(x - 34, y + h / 2), QPointF(x - 4, y + h / 2), theme::cyan());
        }
        p.setPen(theme::muted());
        p.drawText(QRectF(x + w + 10, y, 60, h), Qt::AlignVCenter | Qt::AlignLeft,
                   QStringLiteral("#%1").arg(n - index));
        if (index < n - 1) {
            drawArrow(p, QPointF(x + w / 2, y + h + 2), QPointF(x + w / 2, y + h + gap - 2), theme::muted());
        }
        y += h + gap;
        ++index;
    });
    p.setPen(theme::muted());
    p.drawText(QRectF(x, y - gap + 4, w, 20), Qt::AlignCenter, QStringLiteral("NULL (bottom)"));
}

// ============================================================================
//  Queue: horizontal, FRONT on the left, REAR on the right
// ============================================================================
QueueCanvas::QueueCanvas(const ds::Queue<std::string>* q, QWidget* parent) : DsCanvas(parent), queue(q) {}

QSize QueueCanvas::contentSize() const {
    const int n = static_cast<int>(queue->size());
    return QSize(2 * kMargin + n * 140 + 60, 2 * kMargin + 140);
}

void QueueCanvas::paintContent(QPainter& p) {
    const qreal w = 104, h = 52, gap = 36;
    qreal x = kMargin;
    const qreal y = kMargin + 44;
    const int n = static_cast<int>(queue->size());
    int index = 0;
    queue->forEach([&](const std::string& value) {
        const QRectF r(x, y, w, h);
        NodeStyle style = NodeStyle::Normal;
        if (index == 0 && highlightFront) style = NodeStyle::Highlight;
        else if (index == n - 1 && highlightRear) style = NodeStyle::Highlight;
        else if (index == 0 || index == n - 1) style = NodeStyle::Accent;
        drawNode(p, r, elide(qs(value), 10), style);
        if (index == 0) drawTag(p, QPointF(x + w / 2, y - 26), QStringLiteral("FRONT"), theme::cyan());
        if (index == n - 1) {
            drawTag(p, QPointF(x + w / 2, y + h + 26), QStringLiteral("REAR"), theme::purple());
        }
        if (index < n - 1) {
            drawArrow(p, QPointF(x + w + 2, y + h / 2), QPointF(x + w + gap - 2, y + h / 2), theme::muted());
        }
        x += w + gap;
        ++index;
    });
    p.setPen(theme::muted());
    drawArrow(p, QPointF(x - gap + 2, y + h / 2), QPointF(x - gap + 26, y + h / 2), theme::muted());
    p.setPen(theme::muted());
    p.drawText(QRectF(x - gap + 30, y, 60, h), Qt::AlignVCenter | Qt::AlignLeft, QStringLiteral("NULL"));
}

// ============================================================================
//  Linked list: HEAD -> ... -> TAIL -> NULL
// ============================================================================
ListCanvas::ListCanvas(const ds::LinkedList<std::string>* l, QWidget* parent) : DsCanvas(parent), list(l) {}

QSize ListCanvas::contentSize() const {
    const int n = static_cast<int>(list->size());
    return QSize(2 * kMargin + n * 150 + 80, 2 * kMargin + 140);
}

void ListCanvas::paintContent(QPainter& p) {
    const qreal w = 84, dataW = 84, ptrW = 26, h = 50, gap = 40;
    qreal x = kMargin;
    const qreal y = kMargin + 44;
    const int n = static_cast<int>(list->size());
    int index = 0;
    list->forEach([&](const std::string& value) {
        NodeStyle style = NodeStyle::Normal;
        if (index == foundIndex) style = NodeStyle::Found;
        else if (traversal) style = NodeStyle::Highlight;
        // data part + "next" pointer part
        drawNode(p, QRectF(x, y, dataW, h), elide(qs(value), 8), style);
        const QRectF ptr(x + dataW - 2, y, ptrW, h);
        p.setPen(QPen(styleColor(style), 2));
        p.setBrush(theme::panelLight());
        p.drawRoundedRect(ptr, 6, 6);
        p.setBrush(theme::text());
        p.setPen(Qt::NoPen);
        p.drawEllipse(ptr.center(), 3.5, 3.5);

        if (traversal) {
            drawTag(p, QPointF(x + w / 2, y + h + 22), QString::number(index + 1), theme::cyan());
        }
        if (index == 0) drawTag(p, QPointF(x + w / 2, y - 26), QStringLiteral("HEAD"), theme::cyan());
        if (index == n - 1) {
            drawTag(p, QPointF(x + w / 2 + (n == 1 ? 0 : 0), y - (n == 1 ? 50 : 26)),
                    QStringLiteral("TAIL"), theme::purple());
        }
        const QPointF start(ptr.center());
        const qreal nextX = x + dataW + ptrW + gap;
        if (index < n - 1) {
            drawArrow(p, start, QPointF(nextX - 4, y + h / 2), theme::muted());
        } else {
            drawArrow(p, start, QPointF(nextX - 4, y + h / 2), theme::muted());
            p.setPen(theme::muted());
            p.drawText(QRectF(nextX, y, 60, h), Qt::AlignVCenter | Qt::AlignLeft, QStringLiteral("NULL"));
        }
        x = nextX;
        ++index;
    });
}

// ============================================================================
//  Hash table: bucket array on the left, chains to the right
// ============================================================================
HashCanvas::HashCanvas(const ds::HashTable<std::string>* t, QWidget* parent) : DsCanvas(parent), table(t) {}

QSize HashCanvas::contentSize() const {
    std::size_t longest = 0;
    for (std::size_t i = 0; i < table->capacity(); ++i) longest = qMax(longest, table->bucketLength(i));
    return QSize(2 * kMargin + 110 + static_cast<int>(longest) * 160 + 80,
                 2 * kMargin + static_cast<int>(table->capacity()) * 58);
}

void HashCanvas::paintContent(QPainter& p) {
    const qreal bucketW = 70, h = 42, rowGap = 16, nodeW = 120, gap = 40;
    for (std::size_t i = 0; i < table->capacity(); ++i) {
        const qreal y = kMargin + static_cast<qreal>(i) * (h + rowGap);
        const QRectF bucket(kMargin, y, bucketW, h);
        const bool hotBucket = static_cast<int>(i) == highlightBucket;
        drawNode(p, bucket, QStringLiteral("[%1]").arg(i), hotBucket ? NodeStyle::Accent : NodeStyle::Normal);

        qreal x = kMargin + bucketW + gap;
        QPointF from(bucket.right(), bucket.center().y());
        table->forEachInBucket(i, [&](int key, const std::string& value) {
            const QRectF r(x, y, nodeW, h);
            drawArrow(p, from, QPointF(r.left() - 3, r.center().y()), theme::muted());
            const bool hot = hasHighlight && key == highlightKey;
            drawNode(p, r, QStringLiteral("%1 : %2").arg(key).arg(elide(qs(value), 7)),
                     hot ? NodeStyle::Found : NodeStyle::Normal);
            from = QPointF(r.right(), r.center().y());
            x += nodeW + gap;
        });
        p.setPen(theme::muted());
        if (table->bucketLength(i) == 0) {
            p.drawText(QRectF(kMargin + bucketW + 12, y, 80, h), Qt::AlignVCenter | Qt::AlignLeft,
                       QStringLiteral("NULL"));
        } else {
            drawArrow(p, from, QPointF(from.x() + 24, from.y()), theme::muted());
            p.setPen(theme::muted());
            p.drawText(QRectF(from.x() + 28, y, 60, h), Qt::AlignVCenter | Qt::AlignLeft, QStringLiteral("NULL"));
        }
    }
}

// ============================================================================
//  Binary tree: x = in-order position, y = depth
// ============================================================================
TreeCanvas::TreeCanvas(const ds::BinaryTree<int>* t, QWidget* parent) : DsCanvas(parent), tree(t) {}

void TreeCanvas::setHighlighted(const QSet<int>& values, int found) {
    highlighted = values;
    foundValue = found;
}

QSize TreeCanvas::contentSize() const {
    const int n = static_cast<int>(tree->size());
    const int hgt = tree->height();
    return QSize(2 * kMargin + qMax(1, n) * 64, 2 * kMargin + qMax(1, hgt) * 86);
}

void TreeCanvas::paintContent(QPainter& p) {
    const qreal stepX = 64, stepY = 86, radius = 23;
    auto pos = [&](int x, int depth) {
        return QPointF(kMargin + x * stepX + stepX / 2, kMargin + depth * stepY + radius);
    };
    // edges first
    tree->layout([&](int, int depth, int x, bool hasParent, int parentDepth, int parentX) {
        if (!hasParent) return;
        p.setPen(QPen(theme::border().lighter(170), 2));
        p.drawLine(pos(parentX, parentDepth), pos(x, depth));
    });
    // nodes
    tree->layout([&](int value, int depth, int x, bool, int, int) {
        const QPointF c = pos(x, depth);
        NodeStyle style = NodeStyle::Normal;
        if (value == foundValue) style = NodeStyle::Found;
        else if (highlighted.contains(value)) style = NodeStyle::Highlight;
        else if (order.contains(value)) style = NodeStyle::Accent;
        const QColor col = styleColor(style);
        QColor fill = col;
        fill.setAlpha(style == NodeStyle::Normal ? 45 : 90);
        p.setPen(Qt::NoPen);
        p.setBrush(theme::panel());              // opaque base hides the edges
        p.drawEllipse(c, radius, radius);
        p.setPen(QPen(col, 2));
        p.setBrush(fill);
        p.drawEllipse(c, radius, radius);
        p.setPen(theme::text());
        QFont f = p.font();
        f.setBold(true);
        p.setFont(f);
        p.drawText(QRectF(c.x() - radius, c.y() - radius, 2 * radius, 2 * radius), Qt::AlignCenter,
                   QString::number(value));
        p.setFont(QFont());
        if (order.contains(value)) {
            drawTag(p, QPointF(c.x() + radius, c.y() - radius), QString::number(order.value(value)),
                    theme::amber());
        }
    });
}

// ============================================================================
//  Graph: vertices on a circle, BFS order badges, path highlighted
// ============================================================================
GraphCanvas::GraphCanvas(const ds::Graph* g, QWidget* parent) : DsCanvas(parent), graph(g) {}

void GraphCanvas::setPath(const QList<int>& pathIds) {
    pathVertices.clear();
    pathEdges.clear();
    for (int i = 0; i < pathIds.size(); ++i) {
        pathVertices.insert(pathIds[i]);
        if (i > 0) {
            const int a = qMin(pathIds[i - 1], pathIds[i]);
            const int b = qMax(pathIds[i - 1], pathIds[i]);
            pathEdges.insert(qMakePair(a, b));
        }
    }
}

QSize GraphCanvas::contentSize() const { return QSize(2 * kMargin + 440, 2 * kMargin + 400); }

QPointF GraphCanvas::vertexPos(int index, int total) const {
    const QPointF center(kMargin + 220, kMargin + 200);
    const qreal r = total <= 1 ? 0 : 160;
    const qreal angle = -M_PI / 2 + 2 * M_PI * index / qMax(1, total);
    return center + QPointF(r * qCos(angle), r * qSin(angle));
}

void GraphCanvas::paintContent(QPainter& p) {
    const int total = graph->vertexCount();
    QMap<int, QPointF> positions;
    int index = 0;
    graph->forEachVertex([&](int id, const std::string&) { positions[id] = vertexPos(index++, total); });

    graph->forEachEdge([&](int a, int b) {
        const bool onPath = pathEdges.contains(qMakePair(qMin(a, b), qMax(a, b)));
        p.setPen(QPen(onPath ? theme::green() : theme::border().lighter(180), onPath ? 4 : 2));
        p.drawLine(positions[a], positions[b]);
    });

    const qreal radius = 26;
    graph->forEachVertex([&](int id, const std::string& label) {
        const QPointF c = positions[id];
        NodeStyle style = NodeStyle::Normal;
        if (pathVertices.contains(id)) style = NodeStyle::Found;
        else if (order.contains(id)) style = NodeStyle::Highlight;
        const QColor col = styleColor(style);
        QColor fill = col;
        fill.setAlpha(style == NodeStyle::Normal ? 45 : 90);
        p.setPen(Qt::NoPen);
        p.setBrush(theme::panel());              // opaque base hides the edges
        p.drawEllipse(c, radius, radius);
        p.setPen(QPen(col, 2));
        p.setBrush(fill);
        p.drawEllipse(c, radius, radius);
        p.setPen(theme::text());
        QFont f = p.font();
        f.setBold(true);
        p.setFont(f);
        p.drawText(QRectF(c.x() - radius, c.y() - radius, 2 * radius, 2 * radius), Qt::AlignCenter,
                   QString::number(id));
        p.setFont(QFont());
        const QString name = QString::fromStdString(label);
        if (name != QString::number(id)) {
            const QString shown = elide(name, 16);
            const qreal tw = p.fontMetrics().horizontalAdvance(shown) + 10;
            const QRectF box(c.x() - tw / 2, c.y() + radius + 3, tw, 18);
            p.setPen(Qt::NoPen);
            p.setBrush(theme::panel());
            p.drawRoundedRect(box, 4, 4);
            p.setPen(theme::muted());
            p.drawText(box, Qt::AlignCenter, shown);
        }
        if (order.contains(id)) {
            drawTag(p, QPointF(c.x() + radius, c.y() - radius), QStringLiteral("#%1").arg(order.value(id)),
                    theme::amber());
        }
    });
}
