// ============================================================================
//  GuiSmokeTest.cpp - drives the real widgets through complete sessions (in
//  English and in Arabic) and saves a PNG of every screen.
//  Build with -DESCAPEX_BUILD_GUI_SMOKE_TEST=ON.
//  Usage: GuiSmokeTest <output-folder>
//  (On a machine without a display: set QT_QPA_PLATFORM=offscreen.)
// ============================================================================

#include <QApplication>
#include <QComboBox>
#include <QDialog>
#include <QDir>
#include <QEventLoop>
#include <QLineEdit>
#include <QPushButton>
#include <QSettings>
#include <QTabWidget>
#include <QTimer>

#include <iostream>

#include "GUI/GameWindow.h"
#include "GUI/MainWindow.h"
#include "GUI/SortingWidget.h"
#include "GUI/Tr.h"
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

static QString dir;

static void snap(QWidget* w, const QString& name) {
    settle();
    w->grab().save(dir + "/" + name + ".png");
}

static QPushButton* buttonWithText(QWidget* root, const QString& textPart) {
    for (QPushButton* b : root->findChildren<QPushButton*>()) {
        if (b->isVisible() && b->isEnabled() && b->text().contains(textPart)) return b;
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
    click(gw, T("game.submit"));
}

// Sorts the challenge records in the dialog with the chosen algorithm / key.
static void runChallenge(GameWindow* gw, int algorithm, int key, const QString& shotMidway = QString()) {
    gw->openSortingChallenge();
    settle();
    SortingWidget* sw = gw->challengeWidget();
    if (!sw) return;
    QList<QComboBox*> boxes = sw->findChildren<QComboBox*>();
    boxes[0]->setCurrentIndex(algorithm);
    boxes[1]->setCurrentIndex(key);
    sw->setSpeed(shotMidway.isEmpty() ? 10 : 7);
    sw->startSorting();
    if (!shotMidway.isEmpty()) {
        wait(1800);
        snap(gw->challengeDialog(), shotMidway);
        sw->setSpeed(10);
    }
    for (int i = 0; i < 400 && !sw->isFinished(); ++i) wait(25);
    wait(900);   // completion sweep + submission
}

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    QApplication::setOrganizationName(QStringLiteral("EscapeXSmokeTest"));
    QApplication::setApplicationName(QStringLiteral("EscapeXSmokeTest"));
    QSettings().clear();
    dir = argc > 1 ? QString::fromLocal8Bit(argv[1]) : QStringLiteral("screens");
    QDir().mkpath(dir);

    MainWindow w;
    w.resize(1440, 900);
    w.show();
    w.setLanguage(i18n::Language::English);
    snap(&w, "01_main_menu");

    w.openInstructions();
    snap(&w, "02_instructions");

    // ---- game (English) ---------------------------------------------------
    w.startNewGame();
    GameWindow* gw = w.gameWindow();
    game::GameManager* gm = w.gameManager();
    expect(gm->isPlaying(), "game started");
    click(gw, QStringLiteral("Research Desk"));
    click(gw, QStringLiteral("Request Hint"));
    snap(&w, "03_game_lab");
    click(gw, QStringLiteral("Process Next"));
    expect(gm->hintsUsed() == 1, "hint processed through the queue");
    answer(gw, QStringLiteral("12"));
    expect(gm->wrongAnswers() == 1, "wrong answer rejected");
    answer(gw, QStringLiteral("48"));
    expect(gm->puzzlesSolved() == 1, "puzzle 101 solved via GUI");
    click(gw, QStringLiteral("Take Laboratory Key"));
    expect(gm->getInventory().size() == 1, "key collected via GUI");
    click(gw, QStringLiteral("Go to Archive"));
    expect(gm->getCurrentRoomId() == game::ROOM_ARCHIVE, "moved to archive");
    click(gw, QStringLiteral("Undo"));
    expect(gm->getCurrentRoomId() == game::ROOM_LAB, "undo returned to lab");
    click(gw, QStringLiteral("Go to Archive"));
    click(gw, QStringLiteral("Bookshelves"));
    click(gw, QStringLiteral("Classified Files"));
    click(gw, QStringLiteral("Corrupted Records"));
    expect(!gm->isPuzzleUnlocked(game::PUZZLE_ARCHIVE), "puzzle 102 locked before sorting");
    snap(&w, "04_game_archive_records");

    // wrong property first (Priority) -> message still scrambled
    runChallenge(gw, 1, 1);
    expect(!gm->isSortingChallengeSolved(), "sorting by Priority does not recover the message");
    snap(gw->challengeDialog(), "05_sorting_wrong_key");
    gw->challengeDialog()->close();
    settle();
    // right property (Timestamp) with Quick Sort, screenshot in the middle
    runChallenge(gw, 3, 2, "06_sorting_quick_midway");
    expect(gm->isSortingChallengeSolved(), "sorting by Timestamp recovers the records");
    snap(gw->challengeDialog(), "07_sorting_success");
    gw->challengeDialog()->close();
    settle();

    answer(gw, QStringLiteral("escape"));
    click(gw, QStringLiteral("Take Security Access Card"));
    click(gw, QStringLiteral("Go to Security Control Room"));
    click(gw, QStringLiteral("Computer Monitors"));
    answer(gw, QStringLiteral("486"));
    expect(gm->hasWon(), "victory reached via GUI");
    wait(1300);
    snap(&w, "08_victory");

    // ---- game over ----------------------------------------------------------
    w.startNewGame();
    gm->setRemainingSeconds(1);
    wait(1800);
    expect(gm->isGameOver(), "game over after countdown");
    snap(&w, "09_game_over");

    // ---- visualizer ---------------------------------------------------------
    w.openVisualizer();
    VisualizerWindow* vis = w.visualizerWindow();
    QTabWidget* tabs = vis->tabWidget();
    auto fill = [&](int index, const QString& value) {
        QList<QLineEdit*> edits = tabs->currentWidget()->findChildren<QLineEdit*>();
        if (index < edits.size()) edits[index]->setText(value);
    };
    tabs->setCurrentIndex(3);
    click(tabs->currentWidget(), T("vis.078"));
    fill(0, "17");
    click(tabs->currentWidget(), QStringLiteral("Search"));
    snap(&w, "10_vis_hash");
    tabs->setCurrentIndex(5);
    click(tabs->currentWidget(), T("vis.127"));
    fill(3, "1");
    fill(4, "3");
    click(tabs->currentWidget(), QStringLiteral("Run BFS"));
    snap(&w, "11_vis_graph");
    tabs->setCurrentIndex(6);
    SortingWidget* lab = vis->sortingWidget();
    lab->findChildren<QComboBox*>()[0]->setCurrentIndex(2);   // Merge
    lab->setSpeed(8);
    lab->startSorting();
    wait(1500);
    snap(&w, "12_vis_sorting_merge");
    for (int i = 0; i < 400 && !lab->isFinished(); ++i) wait(25);
    wait(800);
    expect(lab->isFinished(), "lab sorting animation finished");
    snap(&w, "13_vis_sorting_done");

    // ---- Arabic --------------------------------------------------------------
    w.setLanguage(i18n::Language::Arabic);
    settle();
    expect(QApplication::layoutDirection() == Qt::RightToLeft, "Arabic switches to RTL");
    expect(QSettings().value("language").toString() == "ar", "language saved in settings");
    expect(w.visualizerWindow()->tabWidget()->currentIndex() == 6, "same lab tab after switching");
    snap(&w, "14_ar_lab_sorting");
    w.goToMenu();
    snap(&w, "15_ar_main_menu");
    w.openInstructions();
    snap(&w, "16_ar_instructions");

    w.startNewGame();
    gw = w.gameWindow();
    click(gw, T("obj.desk.name"));
    answer(gw, QStringLiteral("48"));
    click(gw, T("game.take", T("item.labKey")));
    click(gw, T("game.goTo", T("room.archive.name")));
    expect(gm->getCurrentRoomId() == game::ROOM_ARCHIVE, "Arabic: moved to the archive");
    click(gw, T("obj.records.name"));
    snap(&w, "17_ar_game_archive");
    runChallenge(gw, 2, 2, "18_ar_sorting_midway");
    expect(gm->isSortingChallengeSolved(), "Arabic: challenge solved");
    snap(gw->challengeDialog(), "19_ar_sorting_success");
    gw->challengeDialog()->close();
    settle();

    // switch back while playing: the running game survives the rebuild
    const int left = gm->remainingSeconds();
    w.setLanguage(i18n::Language::English);
    settle();
    expect(QApplication::layoutDirection() == Qt::LeftToRight, "English restores LTR");
    expect(gm->isPlaying() && gm->getCurrentRoomId() == game::ROOM_ARCHIVE, "game state kept after switching");
    expect(gm->remainingSeconds() <= left, "timer not reset by switching");
    snap(&w, "20_en_after_switch");

    std::cout << (failures == 0 ? "GUI SMOKE TEST PASSED\n" : "GUI SMOKE TEST FAILED\n");
    return failures == 0 ? 0 : 1;
}
