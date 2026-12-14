// ============================================================================
//  GuiSmokeTest.cpp - drives the real widgets through a complete session and
//  saves a PNG of every screen. Build with -DESCAPEX_BUILD_GUI_SMOKE_TEST=ON.
//  Usage: GuiSmokeTest <output-folder>
//  (On a machine without a display: set QT_QPA_PLATFORM=offscreen.)
// ============================================================================

#include <QApplication>
#include <QDir>
#include <QEventLoop>
#include <QFile>
#include <QLineEdit>
#include <QPushButton>
#include <QTabWidget>
#include <QTimer>

#include <iostream>

#include "GUI/GameWindow.h"
#include "GUI/MainWindow.h"
#include "GUI/VisualizerWindow.h"

static int failures = 0;
static void expect(bool ok, const char* what) {
    std::cout << (ok ? "  [ok]   " : "  [FAIL] ") << what << "\n";
    if (!ok) ++failures;
}

static void settle() {
    for (int i = 0; i < 5; ++i) QApplication::processEvents();
}

// Runs the event loop for `ms` milliseconds (lets QTimer-driven code run).
static void wait(int ms) {
    QEventLoop loop;
    QTimer::singleShot(ms, &loop, &QEventLoop::quit);
    loop.exec();
}

static void snap(QWidget* w, const QString& dir, const QString& name) {
    settle();
    w->grab().save(dir + "/" + name + ".png");
}

static QPushButton* buttonWithText(QWidget* root, const QString& textPart) {
    for (QPushButton* b : root->findChildren<QPushButton*>()) {
        if (b->isVisible() && b->text().contains(textPart)) return b;
    }
    return nullptr;
}

static bool click(QWidget* root, const QString& textPart) {
    settle();
    QPushButton* b = buttonWithText(root, textPart);
    if (!b) {
        std::cout << "  (button not found: " << textPart.toStdString() << ")\n";
        return false;
    }
    b->click();
    settle();
    return true;
}

static void answer(GameWindow* gw, const QString& text) {
    QLineEdit* edit = gw->findChild<QLineEdit*>(QStringLiteral("answer"));
    edit->setText(text);
    click(gw, QStringLiteral("Submit"));
}

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    QFile style(QStringLiteral(":/styles/dark.qss"));
    if (style.open(QIODevice::ReadOnly)) app.setStyleSheet(QString::fromUtf8(style.readAll()));
    const QString dir = argc > 1 ? QString::fromLocal8Bit(argv[1]) : QStringLiteral("screens");
    QDir().mkpath(dir);

    MainWindow w;
    w.resize(1440, 900);
    w.show();
    snap(&w, dir, "01_main_menu");

    // ---- instructions
    w.openInstructions();
    snap(&w, dir, "02_instructions");

    // ---- game
    w.startNewGame();
    GameWindow* gw = w.gameWindow();
    game::GameManager* gm = w.gameManager();
    expect(gm->isPlaying(), "game started");
    click(gw, QStringLiteral("Research Desk"));
    click(gw, QStringLiteral("Request Hint"));
    snap(&w, dir, "03_game_lab");
    click(gw, QStringLiteral("Process Next"));
    expect(gm->hintsUsed() == 1, "hint processed through the queue");
    answer(gw, QStringLiteral("12"));
    expect(gm->wrongAnswers() == 1, "wrong answer rejected");
    answer(gw, QStringLiteral("48"));
    expect(gm->puzzlesSolved() == 1, "puzzle 101 solved via GUI");
    click(gw, QStringLiteral("Take Laboratory Key"));
    expect(gm->getInventory().size() == 1, "key collected via GUI");
    snap(&w, dir, "04_game_lab_solved");
    click(gw, QStringLiteral("Go to Archive"));
    expect(gm->getCurrentRoomId() == game::ROOM_ARCHIVE, "moved to archive");
    click(gw, QStringLiteral("Undo"));
    expect(gm->getCurrentRoomId() == game::ROOM_LAB, "undo returned to lab");
    click(gw, QStringLiteral("Go to Archive"));
    click(gw, QStringLiteral("Bookshelves"));
    click(gw, QStringLiteral("Classified Files"));
    answer(gw, QStringLiteral("escape"));
    click(gw, QStringLiteral("Take Security Access Card"));
    snap(&w, dir, "05_game_archive");
    click(gw, QStringLiteral("Go to Security Control Room"));
    click(gw, QStringLiteral("Computer Monitors"));
    snap(&w, dir, "06_game_control");
    answer(gw, QStringLiteral("486"));
    expect(gm->hasWon(), "victory reached via GUI");

    // wait for the delayed "finished" signal
    wait(1300);
    expect(w.isVisible(), "window still open");
    snap(&w, dir, "07_victory");

    // ---- game over
    w.startNewGame();
    gm->setRemainingSeconds(1);
    wait(1800);
    expect(gm->isGameOver(), "game over after countdown");
    snap(&w, dir, "08_game_over");

    // ---- visualizer: run real operations on every tab
    w.openVisualizer();
    VisualizerWindow* vis = w.visualizerWindow();
    QTabWidget* tabs = vis->findChild<QTabWidget*>();

    auto fill = [&](int index, const QString& value) {
        QList<QLineEdit*> edits = tabs->widget(tabs->currentIndex())->findChildren<QLineEdit*>();
        if (index < edits.size()) edits[index]->setText(value);
    };

    tabs->setCurrentIndex(0);
    for (const char* v : {"Key", "Card", "Clue", "Map"}) { fill(0, v); click(tabs->currentWidget(), "Push"); }
    click(tabs->currentWidget(), "Peek");
    snap(&w, dir, "09_vis_stack");

    tabs->setCurrentIndex(1);
    for (const char* v : {"Hint101", "Hint102", "Hint103", "Hint104"}) { fill(0, v); click(tabs->currentWidget(), "Enqueue"); }
    click(tabs->currentWidget(), "Dequeue");
    snap(&w, dir, "10_vis_queue");

    tabs->setCurrentIndex(2);
    for (const char* v : {"Start", "Lab", "Archive", "Control"}) { fill(0, v); click(tabs->currentWidget(), "Insert"); }
    fill(0, "Archive");
    click(tabs->currentWidget(), "Search");
    snap(&w, dir, "11_vis_list");

    tabs->setCurrentIndex(3);
    click(tabs->currentWidget(), "Load collision sample");
    fill(0, "17");
    click(tabs->currentWidget(), "Search");
    snap(&w, dir, "12_vis_hash");

    tabs->setCurrentIndex(4);
    click(tabs->currentWidget(), "Sample tree");
    click(tabs->currentWidget(), "Inorder");
    snap(&w, dir, "13_vis_tree");
    fill(0, "65");
    click(tabs->currentWidget(), "Search");
    snap(&w, dir, "14_vis_tree_search");

    tabs->setCurrentIndex(5);
    click(tabs->currentWidget(), "Load room map");
    fill(3, "1");
    fill(4, "3");
    click(tabs->currentWidget(), "Run BFS");
    snap(&w, dir, "15_vis_graph");

    std::cout << (failures == 0 ? "GUI SMOKE TEST PASSED\n" : "GUI SMOKE TEST FAILED\n");
    return failures == 0 ? 0 : 1;
}
