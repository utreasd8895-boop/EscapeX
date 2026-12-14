#pragma once
// ============================================================================
//  MainWindow.h - application shell. A QStackedWidget switches between:
//    Main Menu | Game Dashboard | Data Structures Lab | Instructions | Result
// ============================================================================

#include <QMainWindow>
#include <memory>

#include "Game/GameManager.h"

class QLabel;
class QPushButton;
class QStackedWidget;
class GameWindow;
class VisualizerWindow;

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override;

    // Used by the GUI smoke test.
    GameWindow* gameWindow() const { return game; }
    VisualizerWindow* visualizerWindow() const { return visualizer; }
    game::GameManager* gameManager() const { return manager.get(); }
    void showPage(QWidget* page);
    QWidget* menuPage() const { return menu; }
    QWidget* instructionsPage() const { return instructions; }
    QWidget* resultPage() const { return result; }

public slots:
    void startNewGame();
    void continueGame();
    void openVisualizer();
    void openInstructions();
    void goToMenu();

private slots:
    void onGameFinished(bool won);

private:
    QWidget* buildMenu();
    QWidget* buildInstructions();
    QWidget* buildResult();

    std::unique_ptr<game::GameManager> manager;
    QStackedWidget* stack = nullptr;
    QWidget* menu = nullptr;
    GameWindow* game = nullptr;
    VisualizerWindow* visualizer = nullptr;
    QWidget* instructions = nullptr;
    QWidget* result = nullptr;

    QPushButton* continueButton = nullptr;
    QLabel* resultTitle = nullptr;
    QLabel* resultSubtitle = nullptr;
    class QGridLayout* resultGrid = nullptr;
    QPushButton* resultPrimary = nullptr;
};
