#include "MainWindow.h"

#include <QApplication>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPainter>
#include <QPushButton>
#include <QRadialGradient>
#include <QStackedWidget>
#include <QTextBrowser>
#include <QVBoxLayout>

#include "GameWindow.h"
#include "Theme.h"
#include "VisualizerWindow.h"

namespace {

// Decorative background: blueprint grid + soft cyan/purple glows.
class GlowBackground : public QWidget {
public:
    explicit GlowBackground(QWidget* parent = nullptr) : QWidget(parent) { setObjectName(QStringLiteral("page")); }

protected:
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        p.fillRect(rect(), theme::background());
        QColor line = theme::grid();
        p.setPen(QPen(line, 1));
        for (int x = 0; x < width(); x += 40) p.drawLine(x, 0, x, height());
        for (int y = 0; y < height(); y += 40) p.drawLine(0, y, width(), y);

        auto glow = [&](QPointF c, qreal r, QColor col) {
            col.setAlpha(70);
            QRadialGradient g(c, r);
            g.setColorAt(0, col);
            g.setColorAt(1, Qt::transparent);
            p.fillRect(rect(), g);
        };
        glow(QPointF(width() * 0.22, height() * 0.25), width() * 0.35, theme::cyan());
        glow(QPointF(width() * 0.80, height() * 0.75), width() * 0.38, theme::purple());
    }
};

QPushButton* menuButton(const QString& text, const char* name = "menuButton") {
    auto* b = new QPushButton(text);
    b->setObjectName(QString::fromLatin1(name));
    b->setCursor(Qt::PointingHandCursor);
    b->setMinimumWidth(320);
    return b;
}

} // namespace

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent), manager(std::make_unique<game::GameManager>()) {
    setWindowTitle(tr("EscapeX - The Mystery Laboratory"));
    setMinimumSize(1200, 760);
    resize(1440, 880);

    stack = new QStackedWidget;
    menu = buildMenu();
    game = new GameWindow(manager.get());
    visualizer = new VisualizerWindow;
    instructions = buildInstructions();
    result = buildResult();
    for (QWidget* w : {menu, static_cast<QWidget*>(game), static_cast<QWidget*>(visualizer), instructions, result}) {
        stack->addWidget(w);
    }
    setCentralWidget(stack);

    connect(game, &GameWindow::finished, this, &MainWindow::onGameFinished);
    connect(game, &GameWindow::menuRequested, this, &MainWindow::goToMenu);
    connect(game, &GameWindow::restartRequested, this, &MainWindow::startNewGame);
    connect(visualizer, &VisualizerWindow::backRequested, this, &MainWindow::goToMenu);

    goToMenu();
}

MainWindow::~MainWindow() = default;

void MainWindow::showPage(QWidget* page) { stack->setCurrentWidget(page); }

// ============================================================================
//  Main menu
// ============================================================================
QWidget* MainWindow::buildMenu() {
    auto* page = new GlowBackground;
    auto* outer = new QVBoxLayout(page);
    outer->addStretch(2);

    auto* title = new QLabel(QStringLiteral(
        "<span style='color:#22d3ee;'>Escape</span><span style='color:#a855f7;'>X</span>"));
    title->setObjectName(QStringLiteral("logo"));
    title->setAlignment(Qt::AlignCenter);
    outer->addWidget(title);

    auto* subtitle = new QLabel(tr("THE MYSTERY LABORATORY"));
    subtitle->setObjectName(QStringLiteral("subtitle"));
    subtitle->setAlignment(Qt::AlignCenter);
    outer->addWidget(subtitle);

    auto* tagline = new QLabel(tr("Three rooms. Three puzzles. Ten minutes before the lockdown becomes permanent."));
    tagline->setObjectName(QStringLiteral("muted"));
    tagline->setAlignment(Qt::AlignCenter);
    outer->addWidget(tagline);
    outer->addSpacing(34);

    auto* buttons = new QVBoxLayout;
    buttons->setSpacing(12);
    auto* start = menuButton(tr("Start Game"), "menuPrimary");
    continueButton = menuButton(tr("Continue Game"));
    auto* lab = menuButton(tr("Data Structures Lab"));
    auto* help = menuButton(tr("Instructions"));
    auto* exit = menuButton(tr("Exit"));
    for (QPushButton* b : {start, continueButton, lab, help, exit}) buttons->addWidget(b, 0, Qt::AlignHCenter);
    outer->addLayout(buttons);
    outer->addStretch(3);

    auto* footer = new QLabel(tr("C++17 • Qt 6 Widgets • Stack • Queue • Linked List • "
                                 "Hash Table • Binary Tree • Graph"));
    footer->setObjectName(QStringLiteral("muted"));
    footer->setAlignment(Qt::AlignCenter);
    outer->addWidget(footer);
    outer->addSpacing(14);

    connect(start, &QPushButton::clicked, this, &MainWindow::startNewGame);
    connect(continueButton, &QPushButton::clicked, this, &MainWindow::continueGame);
    connect(lab, &QPushButton::clicked, this, &MainWindow::openVisualizer);
    connect(help, &QPushButton::clicked, this, &MainWindow::openInstructions);
    connect(exit, &QPushButton::clicked, qApp, &QApplication::quit);
    return page;
}

// ============================================================================
//  Instructions
// ============================================================================
QWidget* MainWindow::buildInstructions() {
    auto* page = new QWidget;
    page->setObjectName(QStringLiteral("page"));
    auto* v = new QVBoxLayout(page);
    v->setContentsMargins(60, 24, 60, 30);
    v->setSpacing(14);

    auto* top = new QHBoxLayout;
    auto* back = new QPushButton(tr("←  Main Menu"));
    back->setCursor(Qt::PointingHandCursor);
    connect(back, &QPushButton::clicked, this, &MainWindow::goToMenu);
    auto* title = new QLabel(tr("How to play"));
    title->setObjectName(QStringLiteral("roomTitle"));
    top->addWidget(back);
    top->addSpacing(14);
    top->addWidget(title, 1);
    v->addLayout(top);

    auto* text = new QTextBrowser;
    text->setOpenExternalLinks(false);
    const int minutes = game::GAME_DURATION_SECONDS / 60;
    text->setHtml(tr(
        "<style>h2{color:#22d3ee;margin-top:18px;} p,li{color:#cbd5e1;font-size:14px;line-height:150%;}"
        "b{color:#e2e8f0;} .ds{color:#a855f7;font-weight:bold;}</style>"
        "<h2>The story</h2>"
        "<p>You wake up inside a secret research laboratory. An unknown security system has triggered a "
        "<b>LOCKDOWN</b>. Find clues, solve three puzzles and reach the exit of the Security Control Room "
        "before the countdown reaches zero.</p>"
        "<h2>Moving between rooms</h2>"
        "<p>The <b>Explore - doors</b> section (left) lists the rooms connected to yours. Locked doors show "
        "<b>[LOCKED]</b>: the Archive opens with the <b>Laboratory Key</b>, the Control Room with the "
        "<b>Security Access Card</b>. The Storage room is optional and always open. The room map is a "
        "<span class='ds'>Graph</span>, and the route under the doors is computed with <span class='ds'>BFS</span>.</p>"
        "<h2>Discovering clues</h2>"
        "<p>Click an object to inspect it. Useful notes are added to <b>Collected clues</b> (right). Objects "
        "with a lock (drawer, safe) open after you solve the room's puzzle - then click <b>Take ...</b> to "
        "collect the item into your inventory.</p>"
        "<h2>Solving puzzles</h2>"
        "<p>The centre panel shows the puzzle of your current room. Type the answer and press <b>Submit</b> "
        "(or Enter). Answers ignore upper/lower case and extra spaces. Puzzles are stored in a "
        "<span class='ds'>Hash Table</span> by ID and unlock in the order of the progression "
        "<span class='ds'>Binary Tree</span>: 101 first, then 102 and 103.</p>"
        "<h2>Hint system</h2>"
        "<p><b>Request Hint</b> adds a request for the current puzzle to the hint <span class='ds'>Queue</span>. "
        "<b>Process Next</b> answers the OLDEST request first (FIFO) and shows the hint in the centre panel. "
        "Used hints are counted in your final result.</p>"
        "<h2>Undo</h2>"
        "<p><b>Undo</b> reverses the most recent reversible action using a <span class='ds'>Stack</span> (LIFO): "
        "moving to a room, collecting an item (its door locks again) or discovering a clue. Solved puzzles, "
        "consumed hints and the timer are <b>never</b> rolled back.</p>"
        "<h2>Countdown</h2>"
        "<p>You have <b>%1 minutes</b>. The timer turns red during the last minute. When it reaches 00:00 the game "
        "is over. The countdown stops as soon as you escape. Every action is written to the "
        "<b>Activity history</b> - a <span class='ds'>Linked List</span>.</p>")
                      .arg(minutes));
    v->addWidget(text, 1);
    return page;
}

// ============================================================================
//  Result (victory / game over)
// ============================================================================
QWidget* MainWindow::buildResult() {
    auto* page = new GlowBackground;
    auto* outer = new QVBoxLayout(page);
    outer->addStretch(2);

    auto* card = new QFrame;
    card->setObjectName(QStringLiteral("panel"));
    card->setFixedWidth(620);
    auto* v = new QVBoxLayout(card);
    v->setContentsMargins(40, 34, 40, 34);
    v->setSpacing(14);

    resultTitle = new QLabel;
    resultTitle->setObjectName(QStringLiteral("resultTitle"));
    resultTitle->setAlignment(Qt::AlignCenter);
    v->addWidget(resultTitle);
    resultSubtitle = new QLabel;
    resultSubtitle->setAlignment(Qt::AlignCenter);
    resultSubtitle->setWordWrap(true);
    resultSubtitle->setObjectName(QStringLiteral("muted"));
    v->addWidget(resultSubtitle);
    auto* statsBox = new QFrame;
    statsBox->setObjectName(QStringLiteral("card"));
    resultGrid = new QGridLayout(statsBox);
    resultGrid->setContentsMargins(24, 14, 24, 14);
    resultGrid->setHorizontalSpacing(30);
    resultGrid->setVerticalSpacing(8);
    v->addWidget(statsBox);

    auto* row = new QHBoxLayout;
    resultPrimary = new QPushButton;
    resultPrimary->setObjectName(QStringLiteral("primary"));
    resultPrimary->setCursor(Qt::PointingHandCursor);
    resultPrimary->setMinimumHeight(42);
    auto* toMenu = new QPushButton(tr("Main Menu"));
    toMenu->setCursor(Qt::PointingHandCursor);
    toMenu->setMinimumHeight(42);
    row->addWidget(resultPrimary);
    row->addWidget(toMenu);
    v->addSpacing(8);
    v->addLayout(row);

    outer->addWidget(card, 0, Qt::AlignHCenter);
    outer->addStretch(3);

    connect(resultPrimary, &QPushButton::clicked, this, &MainWindow::startNewGame);
    connect(toMenu, &QPushButton::clicked, this, &MainWindow::goToMenu);
    return page;
}

void MainWindow::onGameFinished(bool won) {
    const game::GameManager& gm = *manager;
    const QString time = QString::fromStdString(game::GameManager::formatTime(gm.elapsedSeconds()));
    if (won) {
        resultTitle->setText(tr("YOU ESCAPED!"));
        resultTitle->setStyleSheet(QStringLiteral("color:#34d399;"));
        resultSubtitle->setText(tr("The final security code was accepted and the exit door slid open. "
                                   "Congratulations, %1!").arg(QString::fromStdString(gm.getPlayerName())));
        resultPrimary->setText(tr("Play Again"));
    } else {
        resultTitle->setText(tr("SYSTEM LOCKDOWN"));
        resultTitle->setStyleSheet(QStringLiteral("color:#f87171;"));
        resultSubtitle->setText(tr("The countdown reached zero and the laboratory was sealed. "
                                   "Your progress is shown below - try again!"));
        resultPrimary->setText(tr("Restart"));
    }

    const game::Room* room = gm.getCurrentRoom();
    while (QLayoutItem* item = resultGrid->takeAt(0)) {
        delete item->widget();
        delete item;
    }
    int line = 0;
    auto row = [this, &line](const QString& k, const QString& v) {
        auto* key = new QLabel(k);
        key->setObjectName(QStringLiteral("muted"));
        auto* value = new QLabel(v);
        value->setStyleSheet(QStringLiteral("font-weight:700;"));
        resultGrid->addWidget(key, line, 0);
        resultGrid->addWidget(value, line, 1, Qt::AlignRight);
        ++line;
    };
    row(tr("Result"), won ? tr("Escaped") : tr("Failed - time ran out"));
    row(tr("Total time"), time + tr(" of ") + QString::fromStdString(game::GameManager::formatTime(gm.totalSeconds())));
    row(tr("Puzzles solved"), QStringLiteral("%1 / %2").arg(gm.puzzlesSolved()).arg(gm.totalPuzzles()));
    row(tr("Items collected"), QString::number(gm.getInventory().size()));
    row(tr("Clues discovered"), QString::number(gm.getClues().size()));
    row(tr("Hints used"), QString::number(gm.hintsUsed()));
    row(tr("Wrong answers"), QString::number(gm.wrongAnswers()));
    if (room) row(tr("Last room"), QString::fromStdString(room->getName()));
    showPage(result);
}

// ============================================================================
//  Navigation
// ============================================================================
void MainWindow::startNewGame() {
    manager->startGame("Agent");
    game->beginSession();
    showPage(game);
}

void MainWindow::continueGame() {
    if (!manager->isPlaying()) return;
    game->resumeSession();
    showPage(game);
}

void MainWindow::openVisualizer() {
    game->pauseSession();
    showPage(visualizer);
}

void MainWindow::openInstructions() {
    game->pauseSession();
    showPage(instructions);
}

void MainWindow::goToMenu() {
    game->pauseSession();
    continueButton->setVisible(manager->isPlaying());
    showPage(menu);
}
