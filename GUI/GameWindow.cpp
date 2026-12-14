#include "GameWindow.h"

#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QProgressBar>
#include <QPushButton>
#include <QScrollArea>
#include <QStyle>
#include <QTimer>
#include <QVBoxLayout>

#include "RoomScene.h"

using game::GameManager;

namespace {
QString qs(const std::string& s) { return QString::fromStdString(s); }

QFrame* makePanel() {
    auto* f = new QFrame;
    f->setObjectName(QStringLiteral("panel"));
    return f;
}

void clearLayout(QLayout* layout) {
    while (QLayoutItem* item = layout->takeAt(0)) {
        if (QWidget* w = item->widget()) w->deleteLater();
        delete item;
    }
}

QScrollArea* scrollWrap(QWidget* content) {
    auto* area = new QScrollArea;
    area->setWidget(content);
    area->setWidgetResizable(true);
    area->setFrameShape(QFrame::NoFrame);
    area->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    return area;
}
} // namespace

GameWindow::GameWindow(GameManager* manager, QWidget* parent) : QWidget(parent), gm(manager) {
    setObjectName(QStringLiteral("page"));
    timer = new QTimer(this);
    timer->setInterval(1000);
    connect(timer, &QTimer::timeout, this, &GameWindow::onTick);

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(18, 14, 18, 18);
    root->setSpacing(12);

    // ---- top bar -------------------------------------------------------------
    auto* top = new QHBoxLayout;
    auto* brand = new QLabel(QStringLiteral("<span style='color:#22d3ee;font-weight:800;font-size:20px;'>Escape"
                                            "</span><span style='color:#a855f7;font-weight:800;font-size:20px;'>X</span>"
                                            "<span style='color:#94a3b8;font-size:13px;'>&nbsp;&nbsp;The Mystery Laboratory</span>"));
    top->addWidget(brand);
    top->addStretch();
    auto* restartBtn = new QPushButton(tr("Restart"));
    restartBtn->setObjectName(QStringLiteral("danger"));
    restartBtn->setCursor(Qt::PointingHandCursor);
    auto* menuBtn = new QPushButton(tr("Main Menu"));
    menuBtn->setCursor(Qt::PointingHandCursor);
    top->addWidget(restartBtn);
    top->addWidget(menuBtn);
    root->addLayout(top);
    connect(restartBtn, &QPushButton::clicked, this, &GameWindow::restartRequested);
    connect(menuBtn, &QPushButton::clicked, this, &GameWindow::menuRequested);

    // ---- three columns ---------------------------------------------------------
    auto* columns = new QHBoxLayout;
    columns->setSpacing(14);
    columns->addWidget(buildLeftColumn(), 4);
    columns->addWidget(buildCenterColumn(), 5);
    columns->addWidget(buildRightColumn(), 4);
    root->addLayout(columns, 1);
}

QLabel* GameWindow::sectionLabel(const QString& text) {
    auto* l = new QLabel(text.toUpper());
    l->setObjectName(QStringLiteral("sectionLabel"));
    return l;
}

// ============================================================================
//  LEFT column: room
// ============================================================================
QWidget* GameWindow::buildLeftColumn() {
    QFrame* panel = makePanel();
    auto* outer = new QVBoxLayout(panel);
    outer->setContentsMargins(4, 4, 4, 4);

    auto* content = new QWidget;
    auto* v = new QVBoxLayout(content);
    v->setContentsMargins(14, 14, 14, 14);
    v->setSpacing(10);

    v->addWidget(sectionLabel(tr("Current room")));
    roomTitle = new QLabel;
    roomTitle->setObjectName(QStringLiteral("roomTitle"));
    v->addWidget(roomTitle);
    roomSubtitle = new QLabel;
    roomSubtitle->setObjectName(QStringLiteral("muted"));
    v->addWidget(roomSubtitle);

    scene = new RoomScene;
    v->addWidget(scene);

    roomDescription = new QLabel;
    roomDescription->setWordWrap(true);
    roomDescription->setObjectName(QStringLiteral("muted"));
    v->addWidget(roomDescription);

    v->addSpacing(4);
    v->addWidget(sectionLabel(tr("Interactive objects")));
    objectsBox = new QWidget;
    objectsLayout = new QGridLayout(objectsBox);
    objectsLayout->setContentsMargins(0, 0, 0, 0);
    objectsLayout->setHorizontalSpacing(8);
    objectsLayout->setVerticalSpacing(8);
    v->addWidget(objectsBox);

    v->addSpacing(4);
    v->addWidget(sectionLabel(tr("Explore - doors")));
    doorsBox = new QWidget;
    doorsLayout = new QVBoxLayout(doorsBox);
    doorsLayout->setContentsMargins(0, 0, 0, 0);
    doorsLayout->setSpacing(8);
    v->addWidget(doorsBox);

    routeLabel = new QLabel;
    routeLabel->setWordWrap(true);
    routeLabel->setObjectName(QStringLiteral("hintText"));
    v->addWidget(routeLabel);
    v->addStretch();

    outer->addWidget(scrollWrap(content));
    return panel;
}

// ============================================================================
//  CENTER column: puzzle
// ============================================================================
QWidget* GameWindow::buildCenterColumn() {
    QFrame* panel = makePanel();
    auto* outer = new QVBoxLayout(panel);
    outer->setContentsMargins(4, 4, 4, 4);
    auto* content = new QWidget;
    auto* v = new QVBoxLayout(content);
    v->setContentsMargins(16, 14, 16, 14);
    v->setSpacing(10);

    v->addWidget(sectionLabel(tr("Current puzzle")));
    auto* titleRow = new QHBoxLayout;
    puzzleTitle = new QLabel;
    puzzleTitle->setObjectName(QStringLiteral("puzzleTitle"));
    puzzleTitle->setWordWrap(true);
    titleRow->addWidget(puzzleTitle, 1);
    puzzleState = new QLabel;
    puzzleState->setObjectName(QStringLiteral("badge"));
    titleRow->addWidget(puzzleState, 0, Qt::AlignTop);
    v->addLayout(titleRow);

    auto* descCard = new QFrame;
    descCard->setObjectName(QStringLiteral("card"));
    auto* dc = new QVBoxLayout(descCard);
    dc->setContentsMargins(14, 12, 14, 12);
    puzzleDescription = new QLabel;
    puzzleDescription->setWordWrap(true);
    puzzleDescription->setTextInteractionFlags(Qt::TextSelectableByMouse);
    dc->addWidget(puzzleDescription);
    v->addWidget(descCard);

    auto* answerRow = new QHBoxLayout;
    answerEdit = new QLineEdit;
    answerEdit->setPlaceholderText(tr("Type your answer..."));
    answerEdit->setMaxLength(32);
    answerEdit->setObjectName(QStringLiteral("answer"));
    submitButton = new QPushButton(tr("Submit"));
    submitButton->setObjectName(QStringLiteral("primary"));
    submitButton->setCursor(Qt::PointingHandCursor);
    answerRow->addWidget(answerEdit, 1);
    answerRow->addWidget(submitButton);
    v->addLayout(answerRow);
    connect(submitButton, &QPushButton::clicked, this, &GameWindow::onSubmitAnswer);
    connect(answerEdit, &QLineEdit::returnPressed, this, &GameWindow::onSubmitAnswer);

    feedbackLabel = new QLabel;
    feedbackLabel->setWordWrap(true);
    feedbackLabel->setMinimumHeight(22);
    v->addWidget(feedbackLabel);

    v->addWidget(sectionLabel(tr("Observation / clue display")));
    auto* obsCard = new QFrame;
    obsCard->setObjectName(QStringLiteral("card"));
    auto* oc = new QVBoxLayout(obsCard);
    oc->setContentsMargins(14, 12, 14, 12);
    observationLabel = new QLabel;
    observationLabel->setWordWrap(true);
    observationLabel->setMinimumHeight(70);
    observationLabel->setAlignment(Qt::AlignTop | Qt::AlignLeft);
    observationLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
    oc->addWidget(observationLabel);
    v->addWidget(obsCard);

    v->addWidget(sectionLabel(tr("Revealed hints")));
    revealedHintsList = new QListWidget;
    revealedHintsList->setWordWrap(true);
    revealedHintsList->setMinimumHeight(80);
    revealedHintsList->setMaximumHeight(120);
    v->addWidget(revealedHintsList);

    v->addWidget(sectionLabel(tr("Puzzle progression (binary tree)")));
    progressionLabel = new QLabel;
    progressionLabel->setWordWrap(true);
    progressionLabel->setTextFormat(Qt::RichText);
    v->addWidget(progressionLabel);
    v->addStretch();

    outer->addWidget(scrollWrap(content));
    return panel;
}

// ============================================================================
//  RIGHT column: timer, inventory, clues, hints, undo, history
// ============================================================================
QWidget* GameWindow::buildRightColumn() {
    QFrame* panel = makePanel();
    auto* outer = new QVBoxLayout(panel);
    outer->setContentsMargins(4, 4, 4, 4);
    auto* content = new QWidget;
    auto* v = new QVBoxLayout(content);
    v->setContentsMargins(14, 14, 14, 14);
    v->setSpacing(8);

    v->addWidget(sectionLabel(tr("Countdown")));
    timerLabel = new QLabel(QStringLiteral("10:00"));
    timerLabel->setObjectName(QStringLiteral("timer"));
    v->addWidget(timerLabel);
    timeBar = new QProgressBar;
    timeBar->setTextVisible(false);
    timeBar->setFixedHeight(8);
    v->addWidget(timeBar);
    statsLabel = new QLabel;
    statsLabel->setObjectName(QStringLiteral("muted"));
    v->addWidget(statsLabel);

    v->addWidget(sectionLabel(tr("Inventory")));
    inventoryList = new QListWidget;
    inventoryList->setFixedHeight(64);
    v->addWidget(inventoryList);

    v->addWidget(sectionLabel(tr("Collected clues")));
    cluesList = new QListWidget;
    cluesList->setWordWrap(true);
    cluesList->setMinimumHeight(90);
    cluesList->setMaximumHeight(130);
    v->addWidget(cluesList);

    v->addWidget(sectionLabel(tr("Hint queue (FIFO)")));
    auto* hintRow = new QHBoxLayout;
    hintButton = new QPushButton(tr("Request Hint"));
    processHintButton = new QPushButton(tr("Process Next"));
    hintButton->setCursor(Qt::PointingHandCursor);
    processHintButton->setCursor(Qt::PointingHandCursor);
    hintRow->addWidget(hintButton);
    hintRow->addWidget(processHintButton);
    v->addLayout(hintRow);
    pendingHintsList = new QListWidget;
    pendingHintsList->setFixedHeight(58);
    v->addWidget(pendingHintsList);
    connect(hintButton, &QPushButton::clicked, this, &GameWindow::onRequestHint);
    connect(processHintButton, &QPushButton::clicked, this, &GameWindow::onProcessHint);

    v->addWidget(sectionLabel(tr("Undo (stack)")));
    auto* undoRow = new QHBoxLayout;
    undoButton = new QPushButton(tr("Undo"));
    undoButton->setCursor(Qt::PointingHandCursor);
    undoLabel = new QLabel;
    undoLabel->setObjectName(QStringLiteral("muted"));
    undoLabel->setWordWrap(true);
    undoRow->addWidget(undoButton);
    undoRow->addWidget(undoLabel, 1);
    v->addLayout(undoRow);
    connect(undoButton, &QPushButton::clicked, this, &GameWindow::onUndo);

    v->addWidget(sectionLabel(tr("Activity history (linked list)")));
    historyList = new QListWidget;
    historyList->setWordWrap(true);
    historyList->setMinimumHeight(130);
    v->addWidget(historyList, 1);

    outer->addWidget(scrollWrap(content));
    return panel;
}

// ============================================================================
//  Session control
// ============================================================================
void GameWindow::beginSession() {
    endReported = false;
    answerEdit->clear();
    feedbackLabel->clear();
    showObservation(tr("You wake up on the cold floor of a research laboratory. Red lights "
                       "flash: LOCKDOWN. You have %1 minutes before the security system "
                       "seals the building for good.\n\nStart by inspecting the objects around you.")
                        .arg(gm->totalSeconds() / 60));
    refreshAll();
    timer->start();
}

void GameWindow::pauseSession() { timer->stop(); }

void GameWindow::resumeSession() {
    if (gm->isPlaying()) timer->start();
}

bool GameWindow::isSessionRunning() const { return gm->isPlaying(); }

void GameWindow::onTick() {
    gm->tick();
    refreshTimer();
    checkEnd();
}

void GameWindow::checkEnd() {
    if (endReported) return;
    if (gm->hasWon() || gm->isGameOver()) {
        timer->stop();
        endReported = true;
        refreshAll();
        const bool won = gm->hasWon();
        QTimer::singleShot(won ? 900 : 300, this, [this, won]() { emit finished(won); });
    }
}

// ============================================================================
//  Player commands
// ============================================================================
void GameWindow::onSubmitAnswer() {
    const int pid = gm->getCurrentPuzzleId();
    if (pid == 0) {
        showResult({false, "There is no puzzle in this room."});
        return;
    }
    const game::ActionResult r = gm->solvePuzzle(pid, answerEdit->text().toStdString());
    showResult(r);
    if (r.success) answerEdit->clear();
    refreshAll();
    checkEnd();
}

void GameWindow::onRequestHint() {
    const int pid = gm->getCurrentPuzzleId();
    if (pid == 0) {
        showResult({false, "There is no puzzle here to request a hint for."});
        return;
    }
    showResult(gm->requestHint(pid));
    refreshSidebar();
}

void GameWindow::onProcessHint() {
    const game::ActionResult r = gm->processNextHint();
    showResult(r);
    if (r.success) showObservation(qs(r.message));
    refreshAll();
}

void GameWindow::onUndo() {
    showResult(gm->undoLastAction());
    refreshAll();
}

void GameWindow::showResult(const game::ActionResult& result) {
    feedbackLabel->setText(qs(result.message));
    feedbackLabel->setStyleSheet(result.success ? QStringLiteral("color:#34d399;font-weight:600;")
                                                : QStringLiteral("color:#f87171;font-weight:600;"));
}

void GameWindow::showObservation(const QString& text, bool ok) {
    observationLabel->setText(text);
    observationLabel->setStyleSheet(ok ? QString() : QStringLiteral("color:#fca5a5;"));
}

// ============================================================================
//  Refresh from GameManager
// ============================================================================
void GameWindow::refreshAll() {
    refreshRoom();
    refreshPuzzle();
    refreshSidebar();
    refreshTimer();
}

void GameWindow::refreshRoom() {
    const game::Room* room = gm->getCurrentRoom();
    if (room == nullptr) return;
    roomTitle->setText(qs(room->getName()));
    roomSubtitle->setText(tr("Room #%1  -  %2 of 4 rooms on the map")
                              .arg(room->getId())
                              .arg(gm->roomGraph().vertexCount()));
    scene->setRoom(room->getId());
    roomDescription->setText(qs(room->getDescription()));

    // objects
    clearLayout(objectsLayout);
    int row = 0;
    for (const game::ObjectView& o : gm->getCurrentRoomObjects()) {
        QString text = qs(o.name);
        if (o.clueFound) text += QStringLiteral("   ✓ clue");
        if (o.itemTaken) text += QStringLiteral("   ✓ empty");
        auto* inspect = new QPushButton(text);
        inspect->setObjectName(QStringLiteral("object"));
        inspect->setCursor(Qt::PointingHandCursor);
        inspect->setToolTip(tr("Inspect the %1").arg(qs(o.name)));
        const int id = o.id;
        connect(inspect, &QPushButton::clicked, this, [this, id]() {
            const game::ActionResult r = gm->inspectObject(id);
            showObservation(qs(r.message), r.success);
            if (!r.success) showResult(r);
            refreshAll();
        });
        objectsLayout->addWidget(inspect, row, 0);
        if (o.itemAvailable) {
            auto* take = new QPushButton(tr("Take %1").arg(qs(o.item)));
            take->setObjectName(QStringLiteral("primary"));
            take->setCursor(Qt::PointingHandCursor);
            connect(take, &QPushButton::clicked, this, [this, id]() {
                const game::ActionResult r = gm->collectFromObject(id);
                showResult(r);
                if (r.success) showObservation(qs(r.message));
                refreshAll();
            });
            objectsLayout->addWidget(take, row, 1);
        }
        ++row;
    }
    objectsLayout->setColumnStretch(0, 1);

    // doors (graph neighbours)
    clearLayout(doorsLayout);
    for (int id : gm->getAdjacentRooms()) {
        const game::Room* target = gm->getRoom(id);
        if (target == nullptr) continue;
        const bool open = target->isUnlocked();
        auto* btn = new QPushButton(open ? tr("Go to %1  →").arg(qs(target->getName()))
                                         : tr("%1  [LOCKED]").arg(qs(target->getName())));
        btn->setObjectName(open ? QStringLiteral("door") : QStringLiteral("doorLocked"));
        btn->setCursor(Qt::PointingHandCursor);
        connect(btn, &QPushButton::clicked, this, [this, id]() {
            const game::ActionResult r = gm->moveToRoom(id);
            showResult(r);
            if (r.success) {
                const game::Room* now = gm->getCurrentRoom();
                showObservation(tr("You step into the %1.").arg(qs(now->getName())));
            }
            refreshAll();
        });
        doorsLayout->addWidget(btn);
    }

    // BFS route to the final room
    if (gm->getCurrentRoomId() == game::ROOM_CONTROL) {
        routeLabel->setText(tr("You reached the Security Control Room. Enter the final code to escape!"));
    } else {
        QStringList names;
        for (const std::string& n : gm->getRouteTo(game::ROOM_CONTROL)) names << qs(n);
        routeLabel->setText(tr("Shortest route to the exit room (BFS):\n%1").arg(names.join(QStringLiteral("  →  "))));
    }
}

void GameWindow::refreshPuzzle() {
    const int pid = gm->getCurrentPuzzleId();
    const game::Puzzle* p = pid ? gm->getPuzzle(pid) : nullptr;
    QString badgeText;
    QString badgeStyle;
    bool inputEnabled = false;

    if (p == nullptr) {
        puzzleTitle->setText(tr("No puzzle in this room"));
        puzzleDescription->setText(tr("This room has no lock to break. Search the objects for extra clues, "
                                      "then head back through the doors."));
        badgeText = tr("EXPLORE");
        badgeStyle = QStringLiteral("#94a3b8");
    } else {
        puzzleTitle->setText(qs(p->getTitle()));
        puzzleDescription->setText(qs(p->getDescription()));
        if (p->isSolved()) {
            badgeText = tr("SOLVED");
            badgeStyle = QStringLiteral("#34d399");
        } else if (gm->isPuzzleUnlocked(pid)) {
            badgeText = tr("AVAILABLE");
            badgeStyle = QStringLiteral("#22d3ee");
            inputEnabled = gm->isPlaying();
        } else {
            badgeText = tr("LOCKED");
            badgeStyle = QStringLiteral("#f87171");
            puzzleDescription->setText(qs(p->getDescription()) + QStringLiteral("\n\n") +
                                       tr("Locked: %1").arg(qs(gm->puzzleLockReason(pid))));
        }
    }
    puzzleState->setText(badgeText);
    puzzleState->setStyleSheet(QStringLiteral("color:%1;border:1px solid %1;border-radius:9px;"
                                              "padding:3px 10px;font-weight:700;font-size:11px;")
                                   .arg(badgeStyle));
    answerEdit->setEnabled(inputEnabled);
    submitButton->setEnabled(inputEnabled);

    // progression tree chips
    QStringList chips;
    for (int id : gm->puzzles().puzzleIdsInOrder()) {
        QString color = QStringLiteral("#f87171");
        QString state = tr("locked");
        if (gm->puzzles().isSolved(id)) {
            color = QStringLiteral("#34d399");
            state = tr("solved");
        } else if (gm->puzzles().isUnlocked(id)) {
            color = QStringLiteral("#22d3ee");
            state = tr("unlocked");
        }
        chips << QStringLiteral("<span style='color:%1;font-weight:700;'>%2</span> "
                                "<span style='color:#94a3b8;'>(%3)</span>")
                     .arg(color)
                     .arg(id)
                     .arg(state);
    }
    progressionLabel->setText(tr("Root %1 &nbsp;&rarr;&nbsp; left %2 &nbsp;|&nbsp; right %3")
                                  .arg(chips.value(0), chips.value(1), chips.value(2)));
}

void GameWindow::fillList(QListWidget* list, const std::vector<std::string>& items, const QString& emptyText,
                          bool scrollToEnd) {
    list->clear();
    if (items.empty()) {
        auto* placeholder = new QListWidgetItem(emptyText);
        placeholder->setForeground(QColor(0x64, 0x74, 0x8b));
        placeholder->setFlags(Qt::NoItemFlags);
        list->addItem(placeholder);
        return;
    }
    for (const std::string& s : items) list->addItem(qs(s));
    if (scrollToEnd) list->scrollToBottom();
}

void GameWindow::refreshSidebar() {
    fillList(inventoryList, gm->getInventory(), tr("Empty"));
    fillList(cluesList, gm->getClues(), tr("No clues yet - inspect objects"));
    fillList(pendingHintsList, gm->getPendingHints(), tr("No pending requests"));
    fillList(revealedHintsList, gm->getRevealedHints(), tr("No hints revealed yet"));
    fillList(historyList, gm->getActivityHistory(), tr("No activity"), true);

    const int pid = gm->getCurrentPuzzleId();
    const game::Puzzle* p = pid ? gm->getPuzzle(pid) : nullptr;
    const bool playing = gm->isPlaying();
    hintButton->setEnabled(playing && p != nullptr && !p->isSolved());
    processHintButton->setEnabled(playing && gm->pendingHintCount() > 0);
    undoButton->setEnabled(playing && gm->canUndo());
    undoLabel->setText(gm->canUndo() ? tr("Next: %1  (%2 on stack)")
                                           .arg(qs(gm->nextUndoDescription()))
                                           .arg(gm->undoDepth())
                                     : tr("Nothing to undo"));
    statsLabel->setText(tr("Puzzles %1/%2   •   Hints used %3   •   Wrong answers %4")
                            .arg(gm->puzzlesSolved())
                            .arg(gm->totalPuzzles())
                            .arg(gm->hintsUsed())
                            .arg(gm->wrongAnswers()));
}

void GameWindow::refreshTimer() {
    const int left = gm->remainingSeconds();
    timerLabel->setText(qs(GameManager::formatTime(left)));
    const bool danger = left <= 60;
    timerLabel->setStyleSheet(danger ? QStringLiteral("color:#f87171;") : QString());
    timeBar->setRange(0, gm->totalSeconds());
    timeBar->setValue(left);
}
