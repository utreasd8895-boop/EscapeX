#include "SortingWidget.h"

#include <QComboBox>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLinearGradient>
#include <QPainter>
#include <QPushButton>
#include <QScrollArea>
#include <QSlider>
#include <QTimer>
#include <QVBoxLayout>

#include "Game/CorruptedRecords.h"
#include "Theme.h"
#include "Tr.h"

using sorting::Key;
using sorting::Record;
using sorting::Step;
using sorting::StepType;

namespace {

const char* kAlgoKeys[] = {"algo.bubble", "algo.insertion", "algo.merge", "algo.quick"};
const char* kExplainKeys[] = {"sort.explain.bubble", "sort.explain.insertion", "sort.explain.merge", "sort.explain.quick"};
const int kIntervals[] = {900, 650, 450, 320, 230, 160, 110, 70, 40, 15};

QString valueText(const Record& r, Key key) {
    if (key == Key::Timestamp) return qs(game::formatTimestamp(r.timestamp));
    if (key == Key::Priority) return QStringLiteral("P%1").arg(r.priority);
    return QString::number(r.id);
}

QString describe(const Record& r, Key key) {
    return QStringLiteral("#%1 (%2)").arg(r.id).arg(valueText(r, key));
}

QLabel* sectionLabel(const QString& text) {
    auto* l = new QLabel(text);
    l->setObjectName(QStringLiteral("sectionLabel"));
    return l;
}

QWidget* legendChip(const QColor& color, const QString& text) {
    auto* w = new QWidget;
    auto* h = new QHBoxLayout(w);
    h->setContentsMargins(0, 0, 0, 0);
    h->setSpacing(6);
    auto* box = new QLabel;
    box->setFixedSize(14, 14);
    box->setStyleSheet(QStringLiteral("background:%1;border-radius:3px;").arg(color.name()));
    auto* label = new QLabel(text);
    label->setObjectName(QStringLiteral("muted"));
    h->addWidget(box);
    h->addWidget(label);
    return w;
}

} // namespace

// ============================================================================
//  BarCanvas
// ============================================================================
BarCanvas::BarCanvas(QWidget* parent) : QWidget(parent) {
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    setLayoutDirection(Qt::LeftToRight);     // array index 0 is always on the left
}

void BarCanvas::setState(const State& s) {
    state = s;
    update();
}

void BarCanvas::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.fillRect(rect(), theme::panel());
    p.setPen(QPen(theme::grid(), 1));
    for (int y = 0; y < height(); y += 28) p.drawLine(0, y, width(), y);

    const int n = static_cast<int>(state.records.size());
    if (n == 0) return;

    int lo = sorting::keyOf(state.records[0], state.key);
    int hi = lo;
    for (const Record& r : state.records) {
        lo = qMin(lo, sorting::keyOf(r, state.key));
        hi = qMax(hi, sorting::keyOf(r, state.key));
    }

    const qreal left = 18, right = 18;
    const qreal top = state.showFragments ? 46 : 18;
    const qreal bottomText = 44;
    const qreal areaH = height() - top - bottomText;
    const qreal slot = (width() - left - right) / n;
    const qreal barW = qMax<qreal>(8, slot * 0.68);

    // highlight the range the algorithm is working on / merging
    auto shadeRange = [&](int a, int b, const QColor& c) {
        if (a < 0 || b < a) return;
        QColor fill = c;
        fill.setAlpha(28);
        p.fillRect(QRectF(left + a * slot, top - 8, (b - a + 1) * slot, areaH + 8), fill);
    };
    shadeRange(state.rangeLo, state.rangeHi, theme::muted());
    shadeRange(state.mergeLo, state.mergeHi, theme::cyan());

    for (int i = 0; i < n; ++i) {
        const Record& r = state.records[i];
        const int v = sorting::keyOf(r, state.key);
        const qreal frac = hi == lo ? 0.75 : 0.18 + 0.82 * (v - lo) / static_cast<qreal>(hi - lo);
        const qreal h = areaH * frac;
        const qreal x = left + i * slot + (slot - barW) / 2;
        const QRectF bar(x, top + areaH - h, barW, h);

        QColor c = theme::blue();
        if (i < static_cast<int>(state.sorted.size()) && state.sorted[i]) c = theme::green();
        if (state.mergeLo >= 0 && i >= state.mergeLo && i <= state.mergeHi && !(state.sorted.size() > static_cast<std::size_t>(i) && state.sorted[i])) c = theme::cyan();
        if (i == state.pivot) c = theme::purple();
        if (i == state.compareA || i == state.compareB) c = theme::amber();
        if (i == state.movedA || i == state.movedB) c = theme::red();

        if (state.celebrate >= 0 && i <= state.celebrate) {
            QLinearGradient g(bar.topLeft(), bar.bottomLeft());
            g.setColorAt(0, theme::cyan());
            g.setColorAt(1, theme::purple());
            p.setPen(Qt::NoPen);
            p.setBrush(g);
        } else {
            QColor fill = c;
            fill.setAlpha(200);
            p.setPen(QPen(c.lighter(130), 1.5));
            p.setBrush(fill);
        }
        p.drawRoundedRect(bar, 5, 5);

        // value on top of the bar
        p.setPen(theme::text());
        QFont f = font();
        f.setPointSizeF(qMax(7.0, qMin(10.0, slot / 7.0)));
        f.setBold(true);
        p.setFont(f);
        p.drawText(QRectF(left + i * slot, bar.top() - 18, slot, 16), Qt::AlignCenter, valueText(r, state.key));

        // record ID under the bar
        f.setBold(false);
        p.setFont(f);
        p.setPen(theme::muted());
        p.drawText(QRectF(left + i * slot, top + areaH + 4, slot, 16), Qt::AlignCenter, QStringLiteral("#%1").arg(r.id));
        p.drawText(QRectF(left + i * slot, top + areaH + 20, slot, 16), Qt::AlignCenter, QString::number(i));

        // hidden character (challenge)
        if (state.showFragments && r.fragment) {
            const QRectF box(left + i * slot + slot / 2 - 13, 8, 26, 26);
            p.setPen(QPen(state.celebrate >= 0 ? theme::green() : theme::border().lighter(170), 1.5));
            p.setBrush(theme::panelLight());
            p.drawRoundedRect(box, 6, 6);
            QFont ff = font();
            ff.setBold(true);
            ff.setPointSizeF(11);
            p.setFont(ff);
            p.setPen(state.celebrate >= 0 ? theme::green() : theme::amber());
            p.drawText(box, Qt::AlignCenter, QString(QChar(r.fragment)));
        }
    }
}

// ============================================================================
//  SortingWidget
// ============================================================================
SortingWidget::SortingWidget(Mode m, QWidget* parent) : QWidget(parent), mode(m) {
    timer = new QTimer(this);
    celebrateTimer = new QTimer(this);
    celebrateTimer->setInterval(45);
    connect(timer, &QTimer::timeout, this, &SortingWidget::onTimer);
    connect(celebrateTimer, &QTimer::timeout, this, &SortingWidget::onCelebrate);

    auto* root = new QHBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(14);

    // ---------------- left: selectors, bars, legend, buttons -----------------
    auto* left = new QVBoxLayout;
    left->setSpacing(10);

    auto* selectors = new QGridLayout;
    algorithmBox = new QComboBox;
    for (const char* k : kAlgoKeys) algorithmBox->addItem(T(k));
    keyBox = new QComboBox;
    keyBox->addItems({T("key.id"), T("key.priority"), T("key.timestamp")});
    keyBox->setCurrentIndex(mode == Mode::Challenge ? 0 : 2);
    speedSlider = new QSlider(Qt::Horizontal);
    speedSlider->setRange(1, 10);
    speedSlider->setValue(5);
    selectors->addWidget(sectionLabel(T("sort.ui.algorithm")), 0, 0);
    selectors->addWidget(sectionLabel(T("sort.ui.property")), 0, 1);
    selectors->addWidget(sectionLabel(T("sort.ui.speed")), 0, 2);
    selectors->addWidget(algorithmBox, 1, 0);
    selectors->addWidget(keyBox, 1, 1);
    selectors->addWidget(speedSlider, 1, 2);
    left->addLayout(selectors);

    auto* canvasFrame = new QFrame;
    canvasFrame->setObjectName(QStringLiteral("card"));
    auto* cf = new QVBoxLayout(canvasFrame);
    cf->setContentsMargins(4, 4, 4, 4);
    canvas = new BarCanvas;
    cf->addWidget(canvas);
    left->addWidget(canvasFrame, 1);

    auto* legend = new QHBoxLayout;
    legend->setSpacing(16);
    legend->addWidget(legendChip(theme::amber(), T("sort.legend.compare")));
    legend->addWidget(legendChip(theme::red(), T("sort.legend.swap")));
    legend->addWidget(legendChip(theme::purple(), T("sort.legend.pivot")));
    legend->addWidget(legendChip(theme::cyan(), T("sort.legend.merge")));
    legend->addWidget(legendChip(theme::green(), T("sort.legend.sorted")));
    legend->addStretch();
    left->addLayout(legend);

    auto* buttons = new QGridLayout;
    startButton = new QPushButton(T("sort.ui.start"));
    startButton->setObjectName(QStringLiteral("primary"));
    pauseButton = new QPushButton(T("sort.ui.pause"));
    resumeButton = new QPushButton(T("sort.ui.resume"));
    previousButton = new QPushButton(T("sort.ui.previous"));
    nextButton = new QPushButton(T("sort.ui.next"));
    resetButton = new QPushButton(T("sort.ui.reset"));
    resetButton->setObjectName(QStringLiteral("danger"));
    generateButton = new QPushButton(T("sort.ui.generate"));
    QPushButton* all[] = {startButton, pauseButton, resumeButton, previousButton, nextButton, resetButton, generateButton};
    for (QPushButton* b : all) b->setCursor(Qt::PointingHandCursor);
    buttons->addWidget(startButton, 0, 0);
    buttons->addWidget(pauseButton, 0, 1);
    buttons->addWidget(resumeButton, 0, 2);
    buttons->addWidget(previousButton, 0, 3);
    buttons->addWidget(nextButton, 1, 0);
    buttons->addWidget(resetButton, 1, 1);
    buttons->addWidget(generateButton, 1, 2, 1, 2);
    left->addLayout(buttons);
    root->addLayout(left, 1);

    // ---------------- right: statistics, complexity, explanation -------------
    auto* side = new QFrame;
    side->setObjectName(QStringLiteral("panel"));
    side->setFixedWidth(410);
    auto* sideOuter = new QVBoxLayout(side);
    sideOuter->setContentsMargins(2, 2, 2, 2);
    auto* inner = new QWidget;
    auto* v = new QVBoxLayout(inner);
    v->setContentsMargins(14, 12, 14, 12);
    v->setSpacing(8);
    v->addWidget(sectionLabel(T("sort.ui.stats")));
    statsLabel = new QLabel;
    statsLabel->setTextFormat(Qt::RichText);
    v->addWidget(statsLabel);
    stepLabel = new QLabel;
    stepLabel->setObjectName(QStringLiteral("muted"));
    v->addWidget(stepLabel);
    v->addWidget(sectionLabel(T("sort.ui.now")));
    statusLabel = new QLabel(T("sort.ui.ready"));
    statusLabel->setWordWrap(true);
    statusLabel->setMinimumHeight(40);
    v->addWidget(statusLabel);
    v->addWidget(sectionLabel(T("sort.ui.complexity")));
    complexityLabel = new QLabel;
    complexityLabel->setTextFormat(Qt::RichText);
    v->addWidget(complexityLabel);
    v->addWidget(sectionLabel(T("sort.ui.how")));
    explanationLabel = new QLabel;
    explanationLabel->setWordWrap(true);
    explanationLabel->setTextFormat(Qt::RichText);
    explanationLabel->setObjectName(QStringLiteral("muted"));
    v->addWidget(explanationLabel);
    v->addStretch();
    auto* scroll = new QScrollArea;
    scroll->setWidget(inner);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    sideOuter->addWidget(scroll);
    root->addWidget(side);

    connect(startButton, &QPushButton::clicked, this, &SortingWidget::onStart);
    connect(pauseButton, &QPushButton::clicked, this, &SortingWidget::onPause);
    connect(resumeButton, &QPushButton::clicked, this, &SortingWidget::onResume);
    connect(resetButton, &QPushButton::clicked, this, &SortingWidget::onReset);
    connect(nextButton, &QPushButton::clicked, this, &SortingWidget::onNext);
    connect(previousButton, &QPushButton::clicked, this, &SortingWidget::onPrevious);
    connect(generateButton, &QPushButton::clicked, this, &SortingWidget::onGenerate);
    connect(algorithmBox, qOverload<int>(&QComboBox::currentIndexChanged), this, &SortingWidget::onSelectionChanged);
    connect(keyBox, qOverload<int>(&QComboBox::currentIndexChanged), this, &SortingWidget::onSelectionChanged);
    connect(speedSlider, &QSlider::valueChanged, this, &SortingWidget::onSpeedChanged);
    onSpeedChanged(speedSlider->value());

    if (mode == Mode::Lab) {
        std::vector<Record> r(12);
        game::generateRecords(r.data(), 12, labSeed, nullptr);
        setRecords(r);
    } else {
        refreshView();
    }
}

Key SortingWidget::selectedKey() const { return static_cast<Key>(keyBox->currentIndex()); }
sorting::Algorithm SortingWidget::selectedAlgorithm() const {
    return static_cast<sorting::Algorithm>(algorithmBox->currentIndex());
}

void SortingWidget::setRecords(const std::vector<Record>& records) {
    timer->stop();
    celebrateTimer->stop();
    initial = records;
    display = records;
    steps.clear();
    prepared = false;
    finished = false;
    cursor = 0;
    rebuildTo(0);
    statusLabel->setText(T("sort.ui.ready"));
    refreshView();
}

void SortingWidget::setControlsEnabled(bool enabled) {
    controlsEnabled = enabled;
    updateButtons();
}

void SortingWidget::setSpeed(int value) { speedSlider->setValue(value); }

// ---------------------------------------------------------------------------
//  Running the real C++ algorithm
// ---------------------------------------------------------------------------
namespace {
struct VectorSink {
    std::vector<Step>* out;
    void push(const Step& s) { out->push_back(s); }
};
} // namespace

void SortingWidget::prepare() {
    std::vector<Record> work = initial;
    std::vector<Record> temp(work.size() + 1);
    steps.clear();
    VectorSink sink{&steps};
    sorting::sortRecords(selectedAlgorithm(), work.data(), static_cast<int>(work.size()), selectedKey(),
                         temp.data(), sink);
    prepared = true;
    finished = false;
    rebuildTo(0);
}

void SortingWidget::clearTransient() {
    view.compareA = view.compareB = -1;
    view.movedA = view.movedB = -1;
}

void SortingWidget::applyOne(const Step& s, bool describeIt) {
    clearTransient();
    const Key key = selectedKey();
    QString text;
    switch (s.type) {
    case StepType::Compare:
        ++comparisons;
        view.compareA = s.a;
        view.compareB = s.b;
        if (describeIt) text = T("sort.do.compare", describe(display[s.a], key), describe(display[s.b], key));
        break;
    case StepType::Swap: {
        ++swaps;
        const Record t = display[s.a];
        display[s.a] = display[s.b];
        display[s.b] = t;
        view.movedA = s.a;
        view.movedB = s.b;
        if (view.pivot == s.a) view.pivot = s.b;
        else if (view.pivot == s.b) view.pivot = s.a;
        if (describeIt) text = T("sort.do.swap", describe(display[s.b], key), describe(display[s.a], key));
        break;
    }
    case StepType::Overwrite:
        ++moves;
        display[s.a] = s.value;
        view.movedA = s.a;
        if (describeIt) text = T("sort.do.move", describe(s.value, key), N(s.a));
        break;
    case StepType::Pivot:
        view.pivot = s.a;
        view.rangeLo = s.b;
        view.rangeHi = s.c;
        if (describeIt) text = T("sort.do.pivot", describe(display[s.a], key));
        break;
    case StepType::MergeRange:
        view.mergeLo = s.a;
        view.mergeHi = s.b;
        if (describeIt) text = T("sort.do.merge", N(s.a), N(s.c), N(s.b));
        break;
    case StepType::Range:
        view.rangeLo = s.a;
        view.rangeHi = s.b;
        view.mergeLo = view.mergeHi = -1;
        view.pivot = -1;
        if (describeIt) text = T("sort.do.range", N(s.a), N(s.b));
        break;
    case StepType::MarkSorted:
        if (s.a >= 0 && s.a < static_cast<int>(sortedMarks.size())) sortedMarks[s.a] = true;
        if (s.a == view.pivot) view.pivot = -1;
        if (describeIt) text = T("sort.do.sorted", describe(display[s.a], key));
        break;
    }
    if (describeIt) statusLabel->setText(text);
}

void SortingWidget::rebuildTo(int count) {
    display = initial;
    sortedMarks.assign(initial.size(), false);
    comparisons = swaps = moves = 0;
    view = BarCanvas::State();
    for (int i = 0; i < count && i < static_cast<int>(steps.size()); ++i) {
        applyOne(steps[i], i == count - 1);
    }
    cursor = count;
}

void SortingWidget::refreshView() {
    view.records = display;
    view.sorted = sortedMarks;
    view.key = selectedKey();
    view.showFragments = mode == Mode::Challenge;
    canvas->setState(view);

    const int a = algorithmBox->currentIndex();
    statsLabel->setText(QStringLiteral(
        "<table width='100%' cellpadding='3'>"
        "<tr><td style='color:#94a3b8'>%1</td><td align='right' style='color:#fbbf24;font-weight:700'>%2</td></tr>"
        "<tr><td style='color:#94a3b8'>%3</td><td align='right' style='color:#f87171;font-weight:700'>%4</td></tr>"
        "<tr><td style='color:#94a3b8'>%5</td><td align='right' style='color:#f87171;font-weight:700'>%6</td></tr>"
        "<tr><td style='color:#94a3b8'>%7</td><td align='right' style='color:#22d3ee;font-weight:700'>%8</td></tr></table>")
                            .arg(T("sort.stat.comparisons"), N(comparisons), T("sort.stat.swaps"), N(swaps),
                                 T("sort.stat.moves"), N(moves), T("sort.stat.algorithm"), T(kAlgoKeys[a])));
    stepLabel->setText(T("sort.ui.step", N(cursor), N(prepared ? static_cast<long long>(steps.size()) : 0)));
    complexityLabel->setText(complexityHtml());
    explanationLabel->setText(T(kExplainKeys[a]));
    updateButtons();
}

QString SortingWidget::complexityHtml() const {
    struct Row { const char* key; const char* best; const char* avg; const char* worst; const char* space; };
    // short technical names keep the 5-column table narrow (same in both languages)
    const Row rows[] = {{"Bubble", "O(n)", "O(n\u00b2)", "O(n\u00b2)", "O(1)"},
                        {"Insertion", "O(n)", "O(n\u00b2)", "O(n\u00b2)", "O(1)"},
                        {"Merge", "O(n log n)", "O(n log n)", "O(n log n)", "O(n)"},
                        {"Quick", "O(n log n)", "O(n log n)", "O(n\u00b2)", "O(log n)"}};
    QString html = QStringLiteral("<table width='100%' cellpadding='3' style='font-size:11px'>"
                                  "<tr style='color:#94a3b8'><td></td><td>%1</td><td>%2</td><td>%3</td><td>%4</td></tr>")
                       .arg(T("sort.cx.best"), T("sort.cx.avg"), T("sort.cx.worst"), T("sort.cx.space"));
    for (int i = 0; i < 4; ++i) {
        const bool on = i == algorithmBox->currentIndex();
        const QString style = on ? QStringLiteral("color:#22d3ee;font-weight:700;") : QStringLiteral("color:#cbd5e1;");
        html += QStringLiteral("<tr style='%1'><td>%2%3</td><td>%4</td><td>%5</td><td>%6</td><td>%7</td></tr>")
                    .arg(style, on ? QStringLiteral("\u25b6 ") : QString(), QString::fromLatin1(rows[i].key), QString::fromUtf8(rows[i].best),
                         QString::fromUtf8(rows[i].avg), QString::fromUtf8(rows[i].worst), QString::fromUtf8(rows[i].space));
    }
    return html + QStringLiteral("</table>");
}

void SortingWidget::updateButtons() {
    const bool running = timer->isActive();
    const bool animating = celebrateTimer->isActive();
    const bool e = controlsEnabled && !animating;
    startButton->setEnabled(e && !running && !initial.empty());
    pauseButton->setEnabled(e && running);
    resumeButton->setEnabled(e && !running && prepared && !finished && cursor > 0);
    nextButton->setEnabled(e && !finished && !initial.empty());
    previousButton->setEnabled(e && prepared && cursor > 0);
    resetButton->setEnabled(e && prepared);
    generateButton->setEnabled(e && !running);
    algorithmBox->setEnabled(e && !running);
    keyBox->setEnabled(e && !running);
}

// ---------------------------------------------------------------------------
//  Controls
// ---------------------------------------------------------------------------
void SortingWidget::startSorting() { onStart(); }

void SortingWidget::onStart() {
    if (!prepared || finished || cursor == 0) prepare();
    statusLabel->setText(T("sort.ui.started", T(kAlgoKeys[algorithmBox->currentIndex()])));
    timer->start();
    refreshView();
}

void SortingWidget::onPause() {
    timer->stop();
    statusLabel->setText(T("sort.ui.paused"));
    updateButtons();
}

void SortingWidget::onResume() {
    if (!prepared || finished) return;
    timer->start();
    updateButtons();
}

void SortingWidget::onReset() {
    timer->stop();
    celebrateTimer->stop();
    prepared = false;
    finished = false;
    steps.clear();
    rebuildTo(0);
    statusLabel->setText(T("sort.ui.ready"));
    refreshView();
}

void SortingWidget::onNext() {
    timer->stop();
    if (!prepared) prepare();
    if (cursor < static_cast<int>(steps.size())) {
        applyOne(steps[cursor], true);
        ++cursor;
    }
    if (cursor >= static_cast<int>(steps.size())) finish();
    refreshView();
}

void SortingWidget::onPrevious() {
    timer->stop();
    celebrateTimer->stop();
    if (!prepared || cursor == 0) return;
    finished = false;
    rebuildTo(cursor - 1);
    if (cursor == 0) statusLabel->setText(T("sort.ui.ready"));
    refreshView();
}

void SortingWidget::onGenerate() {
    if (mode == Mode::Challenge) {
        emit generateRequested();       // the dialog asks the GameManager
        return;
    }
    labSeed = labSeed * 7u + 13u;
    std::vector<Record> r(12);
    game::generateRecords(r.data(), 12, labSeed, nullptr);
    setRecords(r);
}

void SortingWidget::onTimer() {
    if (cursor < static_cast<int>(steps.size())) {
        applyOne(steps[cursor], true);
        ++cursor;
    }
    if (cursor >= static_cast<int>(steps.size())) finish();
    refreshView();
}

void SortingWidget::onSelectionChanged() { onReset(); }

void SortingWidget::onSpeedChanged(int value) { timer->setInterval(kIntervals[qBound(1, value, 10) - 1]); }

void SortingWidget::finish() {
    if (finished) return;
    timer->stop();
    finished = true;
    clearTransient();
    view.pivot = -1;
    view.mergeLo = view.mergeHi = view.rangeLo = view.rangeHi = -1;
    sortedMarks.assign(display.size(), true);
    view.celebrate = 0;
    celebrateTimer->start();
    statusLabel->setText(T("sort.ui.done", N(comparisons), N(swaps), N(moves)));
}

void SortingWidget::onCelebrate() {
    ++view.celebrate;
    if (view.celebrate >= static_cast<int>(display.size())) {
        celebrateTimer->stop();
        refreshView();
        emit sortingFinished(display, selectedKey(), selectedAlgorithm());
        return;
    }
    view.records = display;
    view.sorted = sortedMarks;
    canvas->setState(view);
}
