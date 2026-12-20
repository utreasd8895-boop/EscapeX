#pragma once
// ============================================================================
//  GameWindow.h - the Game Dashboard.
//  LEFT  : room name, illustration, description, objects, doors, BFS route
//  CENTER: current puzzle, answer input, feedback, observation, revealed hints
//  RIGHT : countdown, progress, inventory, clues, hint queue, undo, history
//
//  All game rules live in GameManager; this class only calls its public
//  methods and redraws from the snapshots it returns.
// ============================================================================

#include <QPointer>
#include <QWidget>

#include "Game/GameManager.h"

class QLabel;
class QLineEdit;
class QListWidget;
class QProgressBar;
class QPushButton;
class QTimer;
class QVBoxLayout;
class QGridLayout;
class QDialog;
class QLabel;
class RoomScene;
class SortingWidget;

class GameWindow : public QWidget {
    Q_OBJECT
public:
    explicit GameWindow(game::GameManager* manager, QWidget* parent = nullptr);

    void beginSession();      // call after GameManager::startGame()
    void pauseSession();      // stop the countdown (e.g. back to menu)
    void resumeSession();
    bool isSessionRunning() const;
    void attachToRunningGame();   // after a language switch rebuilt this page
    void openSortingChallenge();
    SortingWidget* challengeWidget() const { return challengeSorter; }
    QDialog* challengeDialog() const { return sortingDialog; }

signals:
    void finished(bool won);
    void menuRequested();
    void restartRequested();

private slots:
    void onTick();
    void onSubmitAnswer();
    void onRequestHint();
    void onProcessHint();
    void onUndo();

private:
    QWidget* buildLeftColumn();
    QWidget* buildCenterColumn();
    QWidget* buildRightColumn();
    static QLabel* sectionLabel(const QString& text);

    void refreshAll();
    void refreshRoom();
    void refreshPuzzle();
    void refreshSidebar();
    void refreshTimer();
    void showResult(const game::ActionResult& result);
    void showObservation(const QString& text, bool ok = true);
    void checkEnd();
    static void fillList(QListWidget* list, const std::vector<std::string>& items,
                         const QString& emptyText, bool scrollToEnd = false);

    game::GameManager* gm;
    QTimer* timer;

    // left
    QLabel* roomTitle;
    QLabel* roomSubtitle;
    RoomScene* scene;
    QLabel* roomDescription;
    QGridLayout* objectsLayout;
    QWidget* objectsBox;
    QVBoxLayout* doorsLayout;
    QWidget* doorsBox;
    QLabel* routeLabel;

    // center
    QLabel* puzzleTitle;
    QLabel* puzzleState;
    QLabel* puzzleDescription;
    QLineEdit* answerEdit;
    QPushButton* submitButton;
    QLabel* feedbackLabel;
    QLabel* observationLabel;
    QLabel* progressionLabel;
    QListWidget* revealedHintsList;

    // right
    QLabel* timerLabel;
    QProgressBar* timeBar;
    QLabel* statsLabel;
    QListWidget* inventoryList;
    QListWidget* cluesList;
    QListWidget* pendingHintsList;
    QPushButton* hintButton;
    QPushButton* processHintButton;
    QPushButton* undoButton;
    QLabel* undoLabel;
    QListWidget* historyList;

    bool endReported = false;
    QDialog* sortingDialog = nullptr;
    SortingWidget* challengeSorter = nullptr;
    QLabel* challengeResult = nullptr;
};
