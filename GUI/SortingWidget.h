#pragma once
// ============================================================================
//  SortingWidget.h - interactive sorting visualizer.
//
//  The selected C++ algorithm (Algorithms/Sorting.h) sorts a copy of the
//  records and records every step. The widget then REPLAYS those steps:
//  each frame applies one real compare / swap / move / pivot / merge step.
//  Because the full step history is kept, "Previous Step" rebuilds the state
//  by replaying steps 0..k-1 from the initial records.
//
//  Mode::Lab       -> free experimentation (Data Structures Lab tab)
//  Mode::Challenge -> "The Corrupted Records" escape-room challenge
// ============================================================================

#include <QWidget>

#include <vector>

#include "Algorithms/Sorting.h"

class QComboBox;
class QLabel;
class QPushButton;
class QSlider;
class QTimer;

// ---------------------------------------------------------------- bars -----
class BarCanvas : public QWidget {
    Q_OBJECT
public:
    explicit BarCanvas(QWidget* parent = nullptr);

    struct State {
        std::vector<sorting::Record> records;
        std::vector<bool> sorted;
        sorting::Key key = sorting::Key::Timestamp;
        int compareA = -1, compareB = -1;
        int movedA = -1, movedB = -1;
        int pivot = -1;
        int mergeLo = -1, mergeHi = -1;
        int rangeLo = -1, rangeHi = -1;
        int celebrate = -1;          // completion sweep position (-1 = off)
        bool showFragments = false;
    };

    void setState(const State& s);
    QSize sizeHint() const override { return QSize(760, 380); }
    QSize minimumSizeHint() const override { return QSize(420, 300); }

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    State state;
};

// --------------------------------------------------------------- widget ----
class SortingWidget : public QWidget {
    Q_OBJECT
public:
    enum class Mode { Lab, Challenge };

    explicit SortingWidget(Mode mode, QWidget* parent = nullptr);

    void setRecords(const std::vector<sorting::Record>& records);
    std::vector<sorting::Record> currentRecords() const { return display; }
    sorting::Key selectedKey() const;
    sorting::Algorithm selectedAlgorithm() const;
    void setControlsEnabled(bool enabled);

    // used by the GUI smoke test
    void startSorting();
    void setSpeed(int value);
    bool isFinished() const { return finished; }

signals:
    // Emitted when an animation reaches its end (with the final records).
    void sortingFinished(const std::vector<sorting::Record>& result, sorting::Key key,
                         sorting::Algorithm algorithm);
    void generateRequested();       // Challenge mode: ask the game for new records

private slots:
    void onStart();
    void onPause();
    void onResume();
    void onReset();
    void onNext();
    void onPrevious();
    void onGenerate();
    void onTimer();
    void onCelebrate();
    void onSelectionChanged();
    void onSpeedChanged(int value);

private:
    void prepare();                 // run the C++ algorithm, store its steps
    void rebuildTo(int count);      // replay steps [0, count)
    void applyOne(const sorting::Step& s, bool updateMarks);
    void clearTransient();
    void finish();
    void refreshView();
    void updateButtons();
    QString complexityHtml() const;

    Mode mode;
    BarCanvas* canvas;
    QComboBox* algorithmBox;
    QComboBox* keyBox;
    QPushButton* startButton;
    QPushButton* pauseButton;
    QPushButton* resumeButton;
    QPushButton* resetButton;
    QPushButton* nextButton;
    QPushButton* previousButton;
    QPushButton* generateButton;
    QSlider* speedSlider;
    QLabel* statsLabel;
    QLabel* stepLabel;
    QLabel* complexityLabel;
    QLabel* explanationLabel;
    QLabel* statusLabel;
    QTimer* timer;
    QTimer* celebrateTimer;

    std::vector<sorting::Record> initial;
    std::vector<sorting::Record> display;
    std::vector<sorting::Step> steps;
    std::vector<bool> sortedMarks;
    BarCanvas::State view;
    int cursor = 0;
    bool prepared = false;
    bool finished = false;
    bool controlsEnabled = true;
    long comparisons = 0, swaps = 0, moves = 0;
    unsigned int labSeed = 2026u;
};
