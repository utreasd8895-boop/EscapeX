#include "GameWindow.h"

#include <QDateTime>
#include <QDialog>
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
#include "SortingWidget.h"
#include "Tr.h"

using game::GameManager;

namespace {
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
    root->setContentsMargins(18, 10, 18, 18);
    root->setSpacing(12);

    // ---- top bar -------------------------------------------------------------
    auto* top = new QHBoxLayout;
    auto* subtitle = new QLabel(T("app.subtitle"));
    subtitle->setObjectName(QStringLiteral("muted"));
    top->addWidget(subtitle);
    top->addStretch();
    auto* restartBtn = new QPushButton(T("ui.restart"));
    restartBtn->setObjectName(QStringLiteral("danger"));
    restartBtn->setCursor(Qt::PointingHandCursor);
    auto* menuBtn = new QPushButton(T("ui.mainMenu"));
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

    v->addWidget(sectionLabel(T("game.currentRoom")));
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
    v->addWidget(sectionLabel(T("game.objects")));
    objectsBox = new QWidget;
    objectsLayout = new QGridLayout(objectsBox);
    objectsLayout->setContentsMargins(0, 0, 0, 0);
    objectsLayout->setHorizontalSpacing(8);
    objectsLayout->setVerticalSpacing(8);
    v->addWidget(objectsBox);

    v->addSpacing(4);
    v->addWidget(sectionLabel(T("game.doors")));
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

    v->addWidget(sectionLabel(T("game.currentPuzzle")));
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
    answerEdit->setPlaceholderText(T("game.answerPlaceholder"));
    answerEdit->setMaxLength(32);
    answerEdit->setObjectName(QStringLiteral("answer"));
    answerEdit->setLayoutDirection(Qt::LeftToRight);     // answers are digits / Latin letters
    submitButton = new QPushButton(T("game.submit"));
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

    v->addWidget(sectionLabel(T("game.observation")));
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

    v->addWidget(sectionLabel(T("game.revealedHints")));
    revealedHintsList = new QListWidget;
    revealedHintsList->setWordWrap(true);
    revealedHintsList->setMinimumHeight(80);
    revealedHintsList->setMaximumHeight(120);
    v->addWidget(revealedHintsList);

    v->addWidget(sectionLabel(T("game.progression")));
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

    v->addWidget(sectionLabel(T("game.countdown")));
    timerLabel = new QLabel(QStringLiteral("10:00"));
    timerLabel->setObjectName(QStringLiteral("timer"));
    v->addWidget(timerLabel);
    timeBar = new QProgressBar;
    timeBar->setTextVisible(false);
    timeBar->setFixedHeight(8);
    v->addWidget(timeBar);
    statsLabel = new QLabel;
    statsLabel->setObjectName(QStringLiteral("muted"));
    statsLabel->setWordWrap(true);
    v->addWidget(statsLabel);

    v->addWidget(sectionLabel(T("game.inventory")));
    inventoryList = new QListWidget;
    inventoryList->setFixedHeight(64);
    v->addWidget(inventoryList);

    v->addWidget(sectionLabel(T("game.clues")));
    cluesList = new QListWidget;
    cluesList->setWordWrap(true);
    cluesList->setMinimumHeight(90);
    cluesList->setMaximumHeight(130);
    v->addWidget(cluesList);

    v->addWidget(sectionLabel(T("game.hintQueue")));
    auto* hintRow = new QHBoxLayout;
    hintButton = new QPushButton(T("game.requestHint"));
    processHintButton = new QPushButton(T("game.processNext"));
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

    v->addWidget(sectionLabel(T("game.undoStack")));
    auto* undoRow = new QHBoxLayout;
    undoButton = new QPushButton(T("game.undo"));
    undoButton->setCursor(Qt::PointingHandCursor);
    undoLabel = new QLabel;
    undoLabel->setObjectName(QStringLiteral("muted"));
    undoLabel->setWordWrap(true);
    undoRow->addWidget(undoButton);
    undoRow->addWidget(undoLabel, 1);
    v->addLayout(undoRow);
    connect(undoButton, &QPushButton::clicked, this, &GameWindow::onUndo);

    v->addWidget(sectionLabel(T("game.history")));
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
    showObservation(T("game.intro", N(gm->totalSeconds() / 60)));
    refreshAll();
    timer->start();
}

void GameWindow::attachToRunningGame() {
    endReported = !gm->isPlaying();
    const game::Room* room = gm->getCurrentRoom();
    if (room) showObservation(qs(room->getDescription()));
    refreshAll();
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
        if (sortingDialog) sortingDialog->close();
        refreshAll();
        const bool won = gm->hasWon();
        QTimer::singleShot(won ? 900 : 300, this, [this, won]() { emit finished(won); });
    }
}

// ============================================================================
//  Sorting challenge dialog ("The Corrupted Records")
// ============================================================================
void GameWindow::openSortingChallenge() {
    if (sortingDialog) {
        sortingDialog->raise();
        return;
    }
    auto* dlg = new QDialog(this);
    dlg->setAttribute(Qt::WA_DeleteOnClose);
    dlg->setWindowTitle(T("sort.challenge.title"));
    dlg->setObjectName(QStringLiteral("page"));
    dlg->resize(1280, 780);
    auto* v = new QVBoxLayout(dlg);
    v->setContentsMargins(20, 16, 20, 16);
    v->setSpacing(10);

    auto* title = new QLabel(T("sort.challenge.title"));
    title->setObjectName(QStringLiteral("roomTitle"));
    v->addWidget(title);
    auto* story = new QLabel(T("sort.challenge.story"));
    story->setWordWrap(true);
    v->addWidget(story);
    auto* why = new QLabel(T("sort.challenge.why"));
    why->setWordWrap(true);
    why->setTextFormat(Qt::RichText);
    why->setObjectName(QStringLiteral("hintText"));
    v->addWidget(why);

    challengeSorter = new SortingWidget(SortingWidget::Mode::Challenge);
    challengeSorter->setRecords(gm->getCorruptedRecords());
    v->addWidget(challengeSorter, 1);

    auto* bottom = new QHBoxLayout;
    challengeResult = new QLabel(T("sort.challenge.goal"));
    challengeResult->setWordWrap(true);
    challengeResult->setObjectName(QStringLiteral("muted"));
    auto* close = new QPushButton(T("ui.close"));
    close->setCursor(Qt::PointingHandCursor);
    bottom->addWidget(challengeResult, 1);
    bottom->addWidget(close);
    v->addLayout(bottom);

    connect(close, &QPushButton::clicked, dlg, &QDialog::close);
    connect(challengeSorter, &SortingWidget::generateRequested, this, [this]() {
        gm->regenerateCorruptedRecords(static_cast<unsigned int>(QDateTime::currentMSecsSinceEpoch() & 0x7fffffff));
        challengeSorter->setRecords(gm->getCorruptedRecords());
        challengeResult->setText(T("sort.challenge.newRecords"));
        challengeResult->setStyleSheet(QString());
    });
    connect(challengeSorter, &SortingWidget::sortingFinished, this,
            [this](const std::vector<sorting::Record>& result, sorting::Key key, sorting::Algorithm algo) {
                const game::ActionResult r = gm->submitSortedRecords(result, key, algo);
                challengeResult->setText(qs(r.message));
                challengeResult->setStyleSheet(r.success ? QStringLiteral("color:#34d399;font-weight:700;")
                                                         : QStringLiteral("color:#fbbf24;font-weight:600;"));
                if (r.success) {
                    challengeSorter->setControlsEnabled(false);
                    showResult(r);
                    showObservation(qs(r.message));
                }
                refreshAll();
            });
    connect(dlg, &QObject::destroyed, this, [this]() {
        sortingDialog = nullptr;
        challengeSorter = nullptr;
        challengeResult = nullptr;
    });
    sortingDialog = dlg;
    dlg->show();
}

// ============================================================================
//  Player commands
// ============================================================================
void GameWindow::onSubmitAnswer() {
    const int pid = gm->getCurrentPuzzleId();
    if (pid == 0) {
        showResult({false, i18n::t("game.noPuzzleRoom")});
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
        showResult({false, i18n::t("msg.noPuzzleHere")});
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
    roomSubtitle->setText(T("game.roomSubtitle", N(room->getId()), N(gm->roomGraph().vertexCount())));
    scene->setRoom(room->getId());
    roomDescription->setText(qs(room->getDescription()));

    // objects
    clearLayout(objectsLayout);
    int row = 0;
    for (const game::ObjectView& o : gm->getCurrentRoomObjects()) {
        QString text = qs(o.name);
        if (o.clueFound) text += QStringLiteral("   \u2713 ") + T("game.tagClue");
        if (o.itemTaken) text += QStringLiteral("   \u2713 ") + T("game.tagEmpty");
        if (o.opensSortingChallenge && gm->isSortingChallengeSolved()) text += QStringLiteral("   \u2713 ") + T("game.tagRecovered");
        auto* inspect = new QPushButton(text);
        inspect->setObjectName(QStringLiteral("object"));
        inspect->setCursor(Qt::PointingHandCursor);
        inspect->setToolTip(T("game.inspectTip", qs(o.name)));
        const int id = o.id;
        connect(inspect, &QPushButton::clicked, this, [this, id]() {
            const game::ActionResult r = gm->inspectObject(id);
            showObservation(qs(r.message), r.success);
            if (!r.success) showResult(r);
            refreshAll();
        });
        objectsLayout->addWidget(inspect, row, 0);
        if (o.itemAvailable) {
            auto* take = new QPushButton(T("game.take", qs(o.item)));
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
        if (o.opensSortingChallenge && !gm->isSortingChallengeSolved()) {
            auto* open = new QPushButton(T("game.openSorting"));
            open->setObjectName(QStringLiteral("primary"));
            open->setCursor(Qt::PointingHandCursor);
            connect(open, &QPushButton::clicked, this, &GameWindow::openSortingChallenge);
            objectsLayout->addWidget(open, row, 1);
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
        auto* btn = new QPushButton(open ? T("game.goTo", qs(target->getName()))
                                         : T("game.lockedDoor", qs(target->getName())));
        btn->setObjectName(open ? QStringLiteral("door") : QStringLiteral("doorLocked"));
        btn->setCursor(Qt::PointingHandCursor);
        connect(btn, &QPushButton::clicked, this, [this, id]() {
            const game::ActionResult r = gm->moveToRoom(id);
            showResult(r);
            if (r.success) showObservation(T("game.stepInto", qs(gm->getCurrentRoom()->getName())));
            refreshAll();
        });
        doorsLayout->addWidget(btn);
    }

    // BFS route to the final room
    if (gm->getCurrentRoomId() == game::ROOM_CONTROL) {
        routeLabel->setText(T("game.reachedControl"));
    } else {
        QStringList names;
        for (const std::string& n : gm->getRouteTo(game::ROOM_CONTROL)) names << qs(n);
        const QString arrow = i18n::isRightToLeft() ? QStringLiteral("  \u2190  ") : QStringLiteral("  \u2192  ");
        routeLabel->setText(T("game.route", names.join(arrow)));
    }
}

void GameWindow::refreshPuzzle() {
    const int pid = gm->getCurrentPuzzleId();
    const game::Puzzle* p = pid ? gm->getPuzzle(pid) : nullptr;
    QString badgeText;
    QString badgeStyle;
    bool inputEnabled = false;

    if (p == nullptr) {
        puzzleTitle->setText(T("game.noPuzzleTitle"));
        puzzleDescription->setText(T("game.noPuzzleText"));
        badgeText = T("game.badgeExplore");
        badgeStyle = QStringLiteral("#94a3b8");
    } else {
        puzzleTitle->setText(qs(p->getTitle()));
        puzzleDescription->setText(qs(p->getDescription()));
        if (p->isSolved()) {
            badgeText = T("game.badgeSolved");
            badgeStyle = QStringLiteral("#34d399");
        } else if (gm->isPuzzleUnlocked(pid)) {
            badgeText = T("game.badgeAvailable");
            badgeStyle = QStringLiteral("#22d3ee");
            inputEnabled = gm->isPlaying();
        } else {
            badgeText = T("game.badgeLocked");
            badgeStyle = QStringLiteral("#f87171");
            puzzleDescription->setText(qs(p->getDescription()) + QStringLiteral("\n\n") +
                                       T("msg.locked", qs(gm->puzzleLockReason(pid))));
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
        QString state = T("game.stateLocked");
        if (gm->puzzles().isSolved(id)) {
            color = QStringLiteral("#34d399");
            state = T("game.stateSolved");
        } else if (gm->puzzles().isUnlocked(id)) {
            color = QStringLiteral("#22d3ee");
            state = T("game.stateUnlocked");
        }
        chips << QStringLiteral("<span style='color:%1;font-weight:700;'>%2</span> "
                                "<span style='color:#94a3b8;'>(%3)</span>")
                     .arg(color)
                     .arg(id)
                     .arg(state);
    }
    progressionLabel->setText(T("game.treeLine", chips.value(0), chips.value(1), chips.value(2)));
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
    fillList(inventoryList, gm->getInventory(), T("game.empty"));
    fillList(cluesList, gm->getClues(), T("game.noClues"));
    fillList(pendingHintsList, gm->getPendingHints(), T("game.noPending"));
    fillList(revealedHintsList, gm->getRevealedHints(), T("game.noRevealed"));
    fillList(historyList, gm->getActivityHistory(), T("game.noActivity"), true);

    const int pid = gm->getCurrentPuzzleId();
    const game::Puzzle* p = pid ? gm->getPuzzle(pid) : nullptr;
    const bool playing = gm->isPlaying();
    hintButton->setEnabled(playing && p != nullptr && !p->isSolved());
    processHintButton->setEnabled(playing && gm->pendingHintCount() > 0);
    undoButton->setEnabled(playing && gm->canUndo());
    undoLabel->setText(gm->canUndo() ? T("game.nextUndo", qs(gm->nextUndoDescription()), N(gm->undoDepth()))
                                     : T("game.nothingUndo"));
    statsLabel->setText(T("game.stats", N(gm->puzzlesSolved()) + QStringLiteral("/") + N(gm->totalPuzzles()),
                          N(gm->hintsUsed()), N(gm->wrongAnswers())));
}

void GameWindow::refreshTimer() {
    const int left = gm->remainingSeconds();
    timerLabel->setText(qs(GameManager::formatTime(left)));
    const bool danger = left <= 60;
    timerLabel->setStyleSheet(danger ? QStringLiteral("color:#f87171;") : QString());
    timeBar->setRange(0, gm->totalSeconds());
    timeBar->setValue(left);
}
