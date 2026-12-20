#include "GameManager.h"

#include "../Localization/I18n.h"

namespace game {

using i18n::t;

namespace {
std::string str(int v) { return std::to_string(v); }
} // namespace

GameManager::GameManager() { buildWorld(); }

// ============================================================================
//  World definition (all texts are translation keys)
// ============================================================================
void GameManager::buildWorld() {
    rooms.clear();
    roomMap.clear();
    puzzleManager.loadDefaultPuzzles();

    // ---------------- Room 1: Research Laboratory ---------------------------
    Room lab(ROOM_LAB, "room.lab.name", "room.lab.desc", true);
    lab.addObject({11, "obj.desk.name", "obj.desk.desc", "clue.desk", 0, "", false});
    lab.addObject({12, "obj.terminal.name", "obj.terminal.desc", "clue.terminal", 0, "", false});
    lab.addObject({13, "obj.drawer.name", "obj.drawer.desc", "", PUZZLE_LAB, ITEM_LAB_KEY, false});
    lab.addObject({14, "obj.labdoor.name", "obj.labdoor.desc", "", 0, "", false});
    rooms.insert(ROOM_LAB, std::move(lab));

    // ---------------- Room 2: The Archive -----------------------------------
    Room archive(ROOM_ARCHIVE, "room.archive.name", "room.archive.desc", false);
    archive.addObject({21, "obj.shelves.name", "obj.shelves.desc", "clue.bookmark", 0, "", false});
    archive.addObject({22, "obj.files.name", "obj.files.desc", "clue.files", 0, "", false});
    archive.addObject({OBJECT_CORRUPTED_RECORDS, "obj.records.name", "obj.records.desc", "", 0, "", true});
    archive.addObject({23, "obj.safe.name", "obj.safe.desc", "", PUZZLE_ARCHIVE, ITEM_ACCESS_CARD, false});
    rooms.insert(ROOM_ARCHIVE, std::move(archive));

    // ---------------- Room 3: Security Control Room -------------------------
    Room control(ROOM_CONTROL, "room.control.name", "room.control.desc", false);
    control.addObject({31, "obj.monitors.name", "obj.monitors.desc", "clue.monitor", 0, "", false});
    control.addObject({32, "obj.panel.name", "obj.panel.desc", "", 0, "", false});
    control.addObject({33, "obj.keypad.name", "obj.keypad.desc", "", 0, "", false});
    rooms.insert(ROOM_CONTROL, std::move(control));

    // ---------------- Optional room: Storage ---------------------------------
    Room storage(ROOM_STORAGE, "room.storage.name", "room.storage.desc", true);
    storage.addObject({41, "obj.boxes.name", "obj.boxes.desc", "clue.storage", 0, "", false});
    storage.addObject({42, "obj.locker.name", "obj.locker.desc", "", 0, "", false});
    rooms.insert(ROOM_STORAGE, std::move(storage));

    // ---------------- Physical map (Graph) ----------------------------------
    //   Laboratory ---- Archive
    //       |              |
    //    Storage ----- Control Room
    roomMap.addVertex(ROOM_LAB, "Laboratory");
    roomMap.addVertex(ROOM_ARCHIVE, "Archive");
    roomMap.addVertex(ROOM_CONTROL, "Control Room");
    roomMap.addVertex(ROOM_STORAGE, "Storage");
    roomMap.addEdge(ROOM_LAB, ROOM_ARCHIVE);
    roomMap.addEdge(ROOM_ARCHIVE, ROOM_CONTROL);
    roomMap.addEdge(ROOM_LAB, ROOM_STORAGE);
    roomMap.addEdge(ROOM_STORAGE, ROOM_CONTROL);
}

// ============================================================================
//  Lifecycle
// ============================================================================
void GameManager::startGame(const std::string& playerName) {
    buildWorld();                          // rooms locked again, puzzles reset
    undoStack.clear();
    hintQueue.clear();
    history.clear();
    revealedHints.clear();
    remaining = GAME_DURATION_SECONDS;
    hintsUsedCount = 0;
    wrongAnswerCount = 0;
    sortingSolved = false;
    generateRecords(records, RECORD_COUNT, 20261220u, RECORDS_MESSAGE);
    player.reset(playerName.empty() ? "Agent" : playerName, ROOM_LAB);

    log("log.started");
    log("log.wokeUp");
}

void GameManager::restartGame() { startGame(player.getName()); }

void GameManager::tick() {
    if (!isPlaying()) return;              // countdown stops after win / loss
    if (remaining > 0) --remaining;
    if (remaining == 0) {
        player.setStatus(GameStatus::Lost);
        log("log.timeUp");
    }
}

void GameManager::setRemainingSeconds(int seconds) {
    remaining = seconds < 0 ? 0 : (seconds > GAME_DURATION_SECONDS ? GAME_DURATION_SECONDS : seconds);
}

// ============================================================================
//  Navigation
// ============================================================================
ActionResult GameManager::moveToRoom(int roomId) {
    if (!isPlaying()) return notPlaying();
    const int from = player.getCurrentRoom();
    const Room* target = rooms.search(roomId);
    if (target == nullptr) return {false, t("msg.noRoom")};
    if (roomId == from) return {false, t("msg.alreadyInRoom", target->getName())};
    if (!roomMap.isConnected(from, roomId)) {
        return {false, t("msg.noDoor", roomName(from), target->getName())};
    }
    if (!target->isUnlocked()) {
        if (roomId == ROOM_ARCHIVE) return {false, t("msg.doorLockedNeed", target->getName(), t(ITEM_LAB_KEY))};
        if (roomId == ROOM_CONTROL) return {false, t("msg.doorLockedNeed", target->getName(), t(ITEM_ACCESS_CARD))};
        return {false, t("msg.doorLocked", target->getName())};
    }

    Action a;
    a.type = ActionType::Move;
    a.previousRoom = from;
    a.objectId = roomId;
    a.descriptionKey = "undo.move";
    a.argumentKey = target->getNameKey();
    undoStack.push(a);

    player.setCurrentRoom(roomId);
    log("log.entered", target->getNameKey(), true);
    return {true, t("msg.entered", target->getName())};
}

const Room* GameManager::getCurrentRoom() const { return rooms.search(player.getCurrentRoom()); }
const Room* GameManager::getRoom(int roomId) const { return rooms.search(roomId); }

bool GameManager::isRoomUnlocked(int roomId) const {
    const Room* r = rooms.search(roomId);
    return r != nullptr && r->isUnlocked();
}

std::vector<int> GameManager::getAdjacentRooms() const {
    std::vector<int> result;
    roomMap.forEachNeighbor(player.getCurrentRoom(), [&result](int id) { result.push_back(id); });
    return result;
}

std::vector<std::string> GameManager::getRouteTo(int roomId) const {
    ds::LinkedList<int> path;
    std::vector<std::string> names;
    if (roomMap.shortestPath(player.getCurrentRoom(), roomId, path)) {
        path.forEach([&](int id) { names.push_back(roomName(id)); });
    }
    return names;
}

std::vector<int> GameManager::getAllRoomIds() const {
    std::vector<int> ids;
    roomMap.forEachVertex([&ids](int id, const std::string&) { ids.push_back(id); });
    return ids;
}

// ============================================================================
//  Objects
// ============================================================================
ActionResult GameManager::inspectObject(int objectId) {
    if (!isPlaying()) return notPlaying();
    const Room* room = getCurrentRoom();
    const RoomObject* obj = room ? room->findObject(objectId) : nullptr;
    if (obj == nullptr) return {false, t("msg.noObject")};

    std::string message = obj->name() + ": " + obj->description();
    if (!obj->clueKey.empty()) {
        if (player.addClue(obj->clueKey)) {
            Action a;
            a.type = ActionType::DiscoverClue;
            a.objectId = objectId;
            a.data = obj->clueKey;
            a.descriptionKey = "undo.clue";
            a.argumentKey = obj->nameKey;
            undoStack.push(a);
            log("log.foundClue", obj->nameKey, true);
            message += "\n\n" + t("msg.newClue");
        } else {
            message += "\n\n" + t("msg.clueKnown");
        }
    } else {
        log("log.inspected", obj->nameKey, true);
    }

    if (obj->opensSortingChallenge) {
        message += "\n\n" + t(sortingSolved ? "msg.sort.alreadyDone" : "msg.sort.open");
    }

    if (!obj->itemKey.empty()) {
        const std::string item = t(obj->itemKey);
        if (player.hasItem(obj->itemKey)) {
            message += "\n\n" + t("msg.itemTaken", item);
        } else if (puzzleManager.isSolved(obj->requiredPuzzle)) {
            message += "\n\n" + t("msg.itemOpen", item);
        } else {
            message += "\n\n" + t("msg.itemLocked", str(obj->requiredPuzzle));
        }
    }
    return {true, message};
}

ActionResult GameManager::collectFromObject(int objectId) {
    if (!isPlaying()) return notPlaying();
    const Room* room = getCurrentRoom();
    const RoomObject* obj = room ? room->findObject(objectId) : nullptr;
    if (obj == nullptr) return {false, t("msg.noObject")};
    if (obj->itemKey.empty()) return {false, t("msg.nothingToCollect", obj->name())};
    if (!puzzleManager.isSolved(obj->requiredPuzzle)) {
        return {false, t("msg.stillLocked", obj->name(), str(obj->requiredPuzzle))};
    }
    if (!player.collectItem(obj->itemKey)) {
        return {false, t("msg.alreadyHave", t(obj->itemKey))};
    }

    Action a;
    a.type = ActionType::CollectItem;
    a.objectId = objectId;
    a.data = obj->itemKey;
    a.descriptionKey = "undo.collect";
    a.argumentKey = obj->itemKey;
    undoStack.push(a);
    log("log.collected", obj->itemKey, true);

    std::string message = t("msg.collected", t(obj->itemKey));
    const int unlockId = roomUnlockedBy(obj->itemKey);
    if (Room* r = roomById(unlockId)) {
        if (!r->isUnlocked()) {
            r->unlock();
            log("log.unlocked", r->getNameKey(), true);
            message += " " + t("msg.unlockedDoor", r->getName());
        }
    }
    return {true, message};
}

std::vector<ObjectView> GameManager::getCurrentRoomObjects() const {
    std::vector<ObjectView> views;
    const Room* room = getCurrentRoom();
    if (room == nullptr) return views;
    room->getObjects().forEach([&](const RoomObject& o) {
        ObjectView v;
        v.id = o.id;
        v.name = o.name();
        v.hasClue = !o.clueKey.empty();
        v.clueFound = v.hasClue && player.hasClue(o.clueKey);
        v.hasItem = !o.itemKey.empty();
        v.item = o.itemKey.empty() ? std::string() : t(o.itemKey);
        v.itemTaken = v.hasItem && player.hasItem(o.itemKey);
        v.itemAvailable = v.hasItem && !v.itemTaken && puzzleManager.isSolved(o.requiredPuzzle);
        v.opensSortingChallenge = o.opensSortingChallenge;
        views.push_back(v);
    });
    return views;
}

int GameManager::roomUnlockedBy(const std::string& item) {
    if (item == ITEM_LAB_KEY) return ROOM_ARCHIVE;
    if (item == ITEM_ACCESS_CARD) return ROOM_CONTROL;
    return 0;
}

// ============================================================================
//  Sorting challenge
// ============================================================================
std::vector<sorting::Record> GameManager::getCorruptedRecords() const {
    return std::vector<sorting::Record>(records, records + RECORD_COUNT);
}

void GameManager::regenerateCorruptedRecords(unsigned int seed) {
    if (sortingSolved) return;
    generateRecords(records, RECORD_COUNT, seed, RECORDS_MESSAGE);
}

ActionResult GameManager::submitSortedRecords(const std::vector<sorting::Record>& result, sorting::Key key,
                                              sorting::Algorithm algorithm) {
    if (!isPlaying()) return notPlaying();
    if (player.getCurrentRoom() != ROOM_ARCHIVE) return {false, t("msg.sort.wrongRoom")};
    if (sortingSolved) return {false, t("msg.sort.alreadyDone")};
    const int n = static_cast<int>(result.size());
    if (n != RECORD_COUNT || !sameRecords(records, result.data(), n)) {
        return {false, t("msg.sort.invalid")};
    }
    const std::string keyName = t(key == sorting::Key::Id ? "key.id" : key == sorting::Key::Priority ? "key.priority" : "key.timestamp");
    const char* algoKeys[] = {"algo.bubble", "algo.insertion", "algo.merge", "algo.quick"};
    if (!sorting::isSorted(result.data(), n, key)) {
        return {false, t("msg.sort.notSorted", keyName)};
    }
    log("log.sort.attempt", keyName + " / " + t(algoKeys[static_cast<int>(algorithm)]));

    const std::string fragments = readFragments(result.data(), n);
    if (key != sorting::Key::Timestamp) {
        return {false, t("msg.sort.wrongKey", keyName, fragments)};
    }

    // Correct property -> the access code appears.
    for (int i = 0; i < n; ++i) records[i] = result[i];
    sortingSolved = true;
    player.addClue("clue.records");
    log("log.sort.done");
    return {true, t("msg.sort.success", fragments)};
}

// ============================================================================
//  Puzzles
// ============================================================================
int GameManager::getCurrentPuzzleId() const { return puzzleManager.puzzleForRoom(player.getCurrentRoom()); }

const Puzzle* GameManager::getPuzzle(int puzzleId) const { return puzzleManager.getPuzzle(puzzleId); }

bool GameManager::isPuzzleUnlocked(int puzzleId) const {
    const Puzzle* p = puzzleManager.getPuzzle(puzzleId);
    if (p == nullptr || !puzzleManager.isUnlocked(puzzleId) || p->getRoomId() != player.getCurrentRoom()) {
        return false;
    }
    // The Archive cipher can only be read after the records are recovered.
    if (puzzleId == PUZZLE_ARCHIVE && !sortingSolved) return false;
    return true;
}

std::string GameManager::puzzleLockReason(int puzzleId) const {
    const Puzzle* p = puzzleManager.getPuzzle(puzzleId);
    if (p == nullptr) return t("lock.unknown");
    const std::string prereq = puzzleManager.prerequisiteText(puzzleId);
    if (!prereq.empty()) return prereq;
    if (p->getRoomId() != player.getCurrentRoom()) {
        return t("lock.inRoom", roomName(p->getRoomId()));
    }
    if (puzzleId == PUZZLE_ARCHIVE && !sortingSolved) return t("lock.records");
    return std::string();
}

ActionResult GameManager::solvePuzzle(int puzzleId, const std::string& answer) {
    if (!isPlaying()) return notPlaying();
    Puzzle* p = puzzleManager.getPuzzle(puzzleId);
    if (p == nullptr) return {false, t("msg.noPuzzle", str(puzzleId))};
    if (p->isSolved()) return {false, t("msg.puzzleSolvedAlready", p->getTitle())};
    if (!isPuzzleUnlocked(puzzleId)) return {false, t("msg.locked", puzzleLockReason(puzzleId))};
    if (Puzzle::normalize(answer).empty()) return {false, t("msg.typeAnswer")};

    if (!p->checkAnswer(answer)) {
        ++wrongAnswerCount;
        log("log.wrong", str(puzzleId));
        std::string feedback = t("fb.incorrect");
        if (p->isNumeric() && !Puzzle::isAllDigits(answer)) {
            feedback += " " + t("fb.digits");
        } else if (Puzzle::normalize(answer).size() != p->answerLength()) {
            feedback += " " + t(p->isNumeric() ? "fb.lengthDigits" : "fb.lengthLetters", str(static_cast<int>(p->answerLength())));
        } else {
            feedback += " " + t("fb.close");
        }
        feedback += " " + t("fb.needHelp");
        return {false, feedback};
    }

    puzzleManager.markSolved(puzzleId);
    log("log.solved", str(puzzleId));

    if (puzzleId == PUZZLE_FINAL) {
        player.setStatus(GameStatus::Won);   // stops the countdown
        log("log.escaped");
        return {true, t("msg.escaped")};
    }
    std::string msg = t("msg.correct", p->getTitle());
    if (!p->getRewardItem().empty()) msg += " " + t("msg.reward", t(p->getRewardItem()));
    return {true, msg};
}

// ============================================================================
//  Hints (Queue, FIFO)
// ============================================================================
ActionResult GameManager::requestHint(int puzzleId) {
    if (!isPlaying()) return notPlaying();
    const Puzzle* p = puzzleManager.getPuzzle(puzzleId);
    if (p == nullptr) return {false, t("msg.noPuzzleHere")};
    if (p->isSolved()) return {false, t("msg.puzzleSolvedAlready", p->getTitle())};

    bool alreadyQueued = false;
    hintQueue.forEach([&](const HintRequest& r) {
        if (r.puzzleId == puzzleId) alreadyQueued = true;
    });
    if (alreadyQueued) return {false, t("msg.hintQueued", str(puzzleId))};

    hintQueue.enqueue({puzzleId});
    log("log.hintRequested", str(puzzleId));
    return {true, t("msg.hintAdded", str(static_cast<int>(hintQueue.size())))};
}

ActionResult GameManager::processNextHint() {
    if (!isPlaying()) return notPlaying();
    if (hintQueue.isEmpty()) return {false, t("msg.noHints")};
    const HintRequest request = hintQueue.dequeue();   // FIFO
    const Puzzle* p = puzzleManager.getPuzzle(request.puzzleId);
    if (p == nullptr || p->isSolved()) {
        return {true, t("msg.hintSkipped")};
    }
    revealedHints.insertAtEnd(p->getId());
    ++hintsUsedCount;
    log("log.hintRevealed", str(p->getId()));
    return {true, t("msg.hint", p->getTitle(), p->getHint())};
}

std::vector<std::string> GameManager::getPendingHints() const {
    std::vector<std::string> out;
    hintQueue.forEach([&](const HintRequest& r) {
        const Puzzle* p = puzzleManager.getPuzzle(r.puzzleId);
        out.push_back(t("hint.request", p ? p->getTitle() : str(r.puzzleId)));
    });
    return out;
}

std::vector<std::string> GameManager::getRevealedHints() const {
    std::vector<std::string> out;
    revealedHints.forEach([&](int id) {
        const Puzzle* p = puzzleManager.getPuzzle(id);
        if (p) out.push_back("[" + str(id) + "] " + p->getHint());
    });
    return out;
}

// ============================================================================
//  Undo (Stack, LIFO)
// ============================================================================
ActionResult GameManager::undoLastAction() {
    if (!isPlaying()) return notPlaying();
    if (undoStack.isEmpty()) return {false, t("msg.nothingUndo")};
    const Action a = undoStack.pop();

    switch (a.type) {
    case ActionType::Move: {
        player.setCurrentRoom(a.previousRoom);
        const Room* r = rooms.search(a.previousRoom);
        log("log.undoMove", r ? r->getNameKey() : std::string(), true);
        return {true, t("msg.undoMove", roomName(a.previousRoom))};
    }
    case ActionType::CollectItem: {
        player.removeItem(a.data);
        std::string msg = t("msg.undoItem", t(a.data));
        if (Room* r = roomById(roomUnlockedBy(a.data))) {
            // LIFO order guarantees the player is not inside that room now.
            if (r->isUnlocked() && r->getId() != player.getCurrentRoom()) {
                r->lock();
                msg += " " + t("msg.undoRelock", r->getName());
            }
        }
        log("log.undoItem", a.data, true);
        return {true, msg};
    }
    case ActionType::DiscoverClue:
        player.removeClue(a.data);
        log("log.undoClue");
        return {true, t("msg.undoClue")};
    }
    return {false, t("msg.unsupported")};
}

std::string GameManager::nextUndoDescription() const {
    if (undoStack.isEmpty()) return std::string();
    const Action& a = undoStack.peek();
    return t(a.descriptionKey, t(a.argumentKey));
}

// ============================================================================
//  Snapshots & helpers (rendered in the CURRENT language every time)
// ============================================================================
std::vector<std::string> GameManager::getInventory() const {
    std::vector<std::string> out;
    player.getInventory().forEach([&](const std::string& key) { out.push_back(t(key)); });
    return out;
}

std::vector<std::string> GameManager::getClues() const {
    std::vector<std::string> out;
    player.getClues().forEach([&](const std::string& key) { out.push_back(t(key)); });
    return out;
}

std::vector<std::string> GameManager::getActivityHistory() const {
    std::vector<std::string> out;
    history.forEach([&](const LogEntry& e) {
        const std::string arg = e.argumentIsKey ? t(e.argument) : e.argument;
        out.push_back("[" + formatTime(e.elapsed) + "] " + t(e.key, arg));
    });
    return out;
}

void GameManager::log(const std::string& key, const std::string& argument, bool argumentIsKey) {
    history.insertAtEnd({elapsedSeconds(), key, argument, argumentIsKey});
}

ActionResult GameManager::notPlaying() const {
    if (hasWon()) return {false, t("msg.alreadyWon")};
    if (isGameOver()) return {false, t("msg.gameOverNoAction")};
    return {false, t("msg.notStarted")};
}

std::string GameManager::roomName(int roomId) const {
    const Room* r = rooms.search(roomId);
    return r ? r->getName() : t("msg.noRoom");
}

std::string GameManager::formatTime(int seconds) {
    if (seconds < 0) seconds = 0;
    const int m = seconds / 60;
    const int s = seconds % 60;
    std::string out;
    if (m < 10) out += "0";
    out += std::to_string(m) + ":";
    if (s < 10) out += "0";
    out += std::to_string(s);
    return out;
}

} // namespace game
