#include "GameManager.h"

namespace game {

namespace {
template <typename T>
std::vector<T> toVector(const ds::LinkedList<T>& list) {
    std::vector<T> out;                      // snapshot for the GUI only
    out.reserve(list.size());
    list.forEach([&out](const T& v) { out.push_back(v); });
    return out;
}
} // namespace

GameManager::GameManager() { buildWorld(); }

// ============================================================================
//  World definition
// ============================================================================
void GameManager::buildWorld() {
    rooms.clear();
    roomMap.clear();
    puzzleManager.loadDefaultPuzzles();

    // ---------------- Room 1: Research Laboratory ---------------------------
    Room lab(ROOM_LAB, "Research Laboratory",
             "Flickering lights hum above a cluttered research desk. A computer "
             "terminal blinks with a LOCKDOWN warning, a drawer is sealed by a "
             "digital lock, and a heavy door leads to the Archive.",
             true);
    lab.addObject({11, "Research Desk",
                   "Papers are scattered everywhere. One page shows a copy of the "
                   "whiteboard sequence.",
                   "Whiteboard sequence: 3, 6, 12, 24, ?  - the missing number opens the drawer.",
                   0, ""});
    lab.addObject({12, "Computer Terminal",
                   "SECURITY LOG: 'Dr. Vega locked the key in her drawer. The code is "
                   "the next number of her doubling sequence.'",
                   "Terminal log: the drawer code is the next number of a doubling sequence.",
                   0, ""});
    lab.addObject({13, "Locked Drawer",
                   "A small drawer with a digital lock. Something metallic rattles inside.",
                   "", PUZZLE_LAB, ITEM_LAB_KEY});
    lab.addObject({14, "Exit Door",
                   "A reinforced door labelled ARCHIVE. The card reader is off, but "
                   "the old key lock still works - you need the Laboratory Key.",
                   "", 0, ""});
    rooms.insert(ROOM_LAB, std::move(lab));

    // ---------------- Room 2: The Archive -----------------------------------
    Room archive(ROOM_ARCHIVE, "The Archive",
                 "Tall bookshelves full of dusty records. Classified files lie on a "
                 "reading table next to a locked steel safe.",
                 false);
    archive.addObject({21, "Bookshelves",
                       "Between two books you find a bookmark with handwritten notes.",
                       "Bookmark: 'To read the safe, shift every letter ONE step back in the alphabet.'",
                       0, ""});
    archive.addObject({22, "Classified Files",
                       "A folder stamped TOP SECRET. A sticky note repeats the word "
                       "shown on the safe.",
                       "Classified file: the safe word is encrypted as FTDBQF.",
                       0, ""});
    archive.addObject({23, "Locked Safe",
                       "A steel safe with a letter keypad. The display reads: FTDBQF",
                       "", PUZZLE_ARCHIVE, ITEM_ACCESS_CARD});
    rooms.insert(ROOM_ARCHIVE, std::move(archive));

    // ---------------- Room 3: Security Control Room -------------------------
    Room control(ROOM_CONTROL, "Security Control Room",
                 "A wall of monitors watches every room. A security control panel "
                 "glows next to the numerical keypad of the final exit.",
                 false);
    control.addObject({31, "Computer Monitors",
                       "One monitor shows the emergency override instructions.",
                       "Monitor: FINAL CODE = [Laboratory drawer code] followed by "
                       "[number of letters in the Archive password].",
                       0, ""});
    control.addObject({32, "Security Control Panel",
                       "Status: Laboratory OPEN, Archive OPEN, Control Room OPEN, "
                       "Main Exit LOCKED. Awaiting final security code.",
                       "", 0, ""});
    control.addObject({33, "Numerical Keypad",
                       "A keypad next to the final exit. Use the puzzle panel to enter the code.",
                       "", 0, ""});
    rooms.insert(ROOM_CONTROL, std::move(control));

    // ---------------- Optional room: Storage ---------------------------------
    Room storage(ROOM_STORAGE, "Storage Room",
                 "A narrow storage room with supply boxes and an old locker. It "
                 "connects the Laboratory with the Control Room corridor.",
                 true);
    storage.addObject({41, "Supply Boxes",
                       "Under a box you find a sticky note from the security team.",
                       "Sticky note: 'The final security code has exactly 3 digits.'",
                       0, ""});
    storage.addObject({42, "Old Locker",
                       "Empty lab coats and a broken flashlight. Nothing useful.",
                       "", 0, ""});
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
    player.reset(playerName.empty() ? "Agent" : playerName, ROOM_LAB);

    log("Started the game.");
    log("Woke up in the Research Laboratory.");
}

void GameManager::restartGame() { startGame(player.getName()); }

void GameManager::tick() {
    if (!isPlaying()) return;              // countdown stops after win / loss
    if (remaining > 0) --remaining;
    if (remaining == 0) {
        player.setStatus(GameStatus::Lost);
        log("Time is up! The security system sealed the laboratory.");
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
    if (target == nullptr) return {false, "That room does not exist."};
    if (roomId == from) return {false, "You are already in the " + target->getName() + "."};
    if (!roomMap.isConnected(from, roomId)) {
        return {false, "There is no direct door from the " + roomName(from) + " to the " +
                           target->getName() + "."};
    }
    if (!target->isUnlocked()) {
        std::string need = roomId == ROOM_ARCHIVE ? std::string(" You need the ") + ITEM_LAB_KEY + "."
                         : roomId == ROOM_CONTROL ? std::string(" You need the ") + ITEM_ACCESS_CARD + "."
                                                  : std::string();
        return {false, "The door to the " + target->getName() + " is locked." + need};
    }

    Action a;
    a.type = ActionType::Move;
    a.previousRoom = from;
    a.objectId = roomId;
    a.description = "Move to " + target->getName();
    undoStack.push(a);

    player.setCurrentRoom(roomId);
    log("Entered the " + target->getName() + ".");
    return {true, "You entered the " + target->getName() + "."};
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
    if (obj == nullptr) return {false, "There is no such object here."};

    std::string message = obj->name + ": " + obj->description;
    if (!obj->clue.empty()) {
        if (player.addClue(obj->clue)) {
            Action a;
            a.type = ActionType::DiscoverClue;
            a.objectId = objectId;
            a.data = obj->clue;
            a.description = "Discover clue at " + obj->name;
            undoStack.push(a);
            log("Found a clue at the " + obj->name + ".");
            message += "\n\nNew clue added to your notebook.";
        } else {
            message += "\n\n(You already noted this clue.)";
        }
    } else {
        log("Inspected the " + obj->name + ".");
    }

    if (!obj->item.empty()) {
        if (player.hasItem(obj->item)) {
            message += "\n\nIt is empty now - you already took the " + obj->item + ".";
        } else if (puzzleManager.isSolved(obj->requiredPuzzle)) {
            message += "\n\nIt is open! You can take the " + obj->item + ".";
        } else {
            message += "\n\nIt is locked. Solve Puzzle " + std::to_string(obj->requiredPuzzle) +
                       " to open it.";
        }
    }
    return {true, message};
}

ActionResult GameManager::collectFromObject(int objectId) {
    if (!isPlaying()) return notPlaying();
    const Room* room = getCurrentRoom();
    const RoomObject* obj = room ? room->findObject(objectId) : nullptr;
    if (obj == nullptr) return {false, "There is no such object here."};
    if (obj->item.empty()) return {false, "There is nothing to collect from the " + obj->name + "."};
    if (!puzzleManager.isSolved(obj->requiredPuzzle)) {
        return {false, "The " + obj->name + " is still locked. Solve Puzzle " +
                           std::to_string(obj->requiredPuzzle) + " first."};
    }
    if (!player.collectItem(obj->item)) {
        return {false, "You already have the " + obj->item + "."};
    }

    Action a;
    a.type = ActionType::CollectItem;
    a.objectId = objectId;
    a.data = obj->item;
    a.description = "Collect " + obj->item;
    undoStack.push(a);
    log("Collected the " + obj->item + ".");

    std::string message = "You collected the " + obj->item + ".";
    const int unlockId = roomUnlockedBy(obj->item);
    if (Room* r = roomById(unlockId)) {
        if (!r->isUnlocked()) {
            r->unlock();
            log("Unlocked the door to the " + r->getName() + ".");
            message += " The door to the " + r->getName() + " is now unlocked!";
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
        v.name = o.name;
        v.hasClue = !o.clue.empty();
        v.clueFound = v.hasClue && player.hasClue(o.clue);
        v.hasItem = !o.item.empty();
        v.item = o.item;
        v.itemTaken = v.hasItem && player.hasItem(o.item);
        v.itemAvailable = v.hasItem && !v.itemTaken && puzzleManager.isSolved(o.requiredPuzzle);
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
//  Puzzles
// ============================================================================
int GameManager::getCurrentPuzzleId() const { return puzzleManager.puzzleForRoom(player.getCurrentRoom()); }

const Puzzle* GameManager::getPuzzle(int puzzleId) const { return puzzleManager.getPuzzle(puzzleId); }

bool GameManager::isPuzzleUnlocked(int puzzleId) const {
    const Puzzle* p = puzzleManager.getPuzzle(puzzleId);
    return p != nullptr && puzzleManager.isUnlocked(puzzleId) &&
           p->getRoomId() == player.getCurrentRoom();
}

std::string GameManager::puzzleLockReason(int puzzleId) const {
    const Puzzle* p = puzzleManager.getPuzzle(puzzleId);
    if (p == nullptr) return "Unknown puzzle.";
    const std::string prereq = puzzleManager.prerequisiteText(puzzleId);
    if (!prereq.empty()) return prereq;
    if (p->getRoomId() != player.getCurrentRoom()) {
        return "This puzzle is in the " + roomName(p->getRoomId()) + ".";
    }
    return std::string();
}

ActionResult GameManager::solvePuzzle(int puzzleId, const std::string& answer) {
    if (!isPlaying()) return notPlaying();
    Puzzle* p = puzzleManager.getPuzzle(puzzleId);
    if (p == nullptr) return {false, "Puzzle " + std::to_string(puzzleId) + " does not exist."};
    if (p->isSolved()) return {false, p->getTitle() + " is already solved."};
    if (!isPuzzleUnlocked(puzzleId)) return {false, "Locked: " + puzzleLockReason(puzzleId)};
    if (Puzzle::normalize(answer).empty()) return {false, "Type an answer first."};

    if (!p->checkAnswer(answer)) {
        ++wrongAnswerCount;
        log("Wrong answer for Puzzle " + std::to_string(puzzleId) + ".");
        std::string feedback = "Incorrect answer.";
        if (p->isNumeric() && !Puzzle::isAllDigits(answer)) {
            feedback += " This lock only accepts digits.";
        } else if (Puzzle::normalize(answer).size() != p->answerLength()) {
            feedback += " The answer should have " + std::to_string(p->answerLength()) +
                        (p->isNumeric() ? " digits." : " letters.");
        } else {
            feedback += " You are close - re-read your clues.";
        }
        feedback += " Need help? Request a hint.";
        return {false, feedback};
    }

    puzzleManager.markSolved(puzzleId);
    log("Solved Puzzle " + std::to_string(puzzleId) + ".");

    if (puzzleId == PUZZLE_FINAL) {
        player.setStatus(GameStatus::Won);   // stops the countdown
        log("Entered the final security code. The exit opened - ESCAPED!");
        return {true, "ACCESS GRANTED. The final exit slides open - you escaped!"};
    }
    std::string msg = "Correct! " + p->getTitle() + " solved.";
    if (!p->getRewardItem().empty()) {
        msg += " Something unlocked - take the " + p->getRewardItem() + " from the room.";
    }
    return {true, msg};
}

// ============================================================================
//  Hints (Queue, FIFO)
// ============================================================================
ActionResult GameManager::requestHint(int puzzleId) {
    if (!isPlaying()) return notPlaying();
    const Puzzle* p = puzzleManager.getPuzzle(puzzleId);
    if (p == nullptr) return {false, "There is no puzzle to request a hint for here."};
    if (p->isSolved()) return {false, p->getTitle() + " is already solved."};

    bool alreadyQueued = false;
    hintQueue.forEach([&](const HintRequest& r) {
        if (r.puzzleId == puzzleId) alreadyQueued = true;
    });
    if (alreadyQueued) return {false, "A hint for Puzzle " + std::to_string(puzzleId) + " is already waiting in the queue."};

    hintQueue.enqueue({puzzleId, "Hint for " + p->getTitle()});
    log("Requested a hint for Puzzle " + std::to_string(puzzleId) + ".");
    return {true, "Hint request added to the queue (position " + std::to_string(hintQueue.size()) + ")."};
}

ActionResult GameManager::processNextHint() {
    if (!isPlaying()) return notPlaying();
    if (hintQueue.isEmpty()) return {false, "No hint requests are waiting."};
    const HintRequest request = hintQueue.dequeue();   // FIFO
    const Puzzle* p = puzzleManager.getPuzzle(request.puzzleId);
    if (p == nullptr || p->isSolved()) {
        return {true, "Skipped a request for an already solved puzzle."};
    }
    const std::string text = "[" + std::to_string(p->getId()) + "] " + p->getHint();
    revealedHints.insertAtEnd(text);
    ++hintsUsedCount;
    log("Revealed a hint for Puzzle " + std::to_string(p->getId()) + ".");
    return {true, "HINT - " + p->getTitle() + ":\n" + p->getHint()};
}

std::vector<std::string> GameManager::getPendingHints() const {
    std::vector<std::string> out;
    hintQueue.forEach([&out](const HintRequest& r) { out.push_back(r.description); });
    return out;
}

std::vector<std::string> GameManager::getRevealedHints() const { return toVector(revealedHints); }

// ============================================================================
//  Undo (Stack, LIFO)
// ============================================================================
ActionResult GameManager::undoLastAction() {
    if (!isPlaying()) return notPlaying();
    if (undoStack.isEmpty()) return {false, "Nothing to undo."};
    const Action a = undoStack.pop();

    switch (a.type) {
    case ActionType::Move:
        player.setCurrentRoom(a.previousRoom);
        log("Undo: returned to the " + roomName(a.previousRoom) + ".");
        return {true, "Undo: you are back in the " + roomName(a.previousRoom) + "."};

    case ActionType::CollectItem: {
        player.removeItem(a.data);
        std::string msg = "Undo: the " + a.data + " was put back.";
        if (Room* r = roomById(roomUnlockedBy(a.data))) {
            // LIFO order guarantees the player is not inside that room now.
            if (r->isUnlocked() && r->getId() != player.getCurrentRoom()) {
                r->lock();
                msg += " The door to the " + r->getName() + " locked again.";
            }
        }
        log("Undo: returned the " + a.data + ".");
        return {true, msg};
    }

    case ActionType::DiscoverClue:
        player.removeClue(a.data);
        log("Undo: removed a clue from the notebook.");
        return {true, "Undo: the last discovered clue was removed from your notebook."};
    }
    return {false, "Unsupported action."};
}

std::string GameManager::nextUndoDescription() const {
    return undoStack.isEmpty() ? std::string() : undoStack.peek().description;
}

// ============================================================================
//  Snapshots & helpers
// ============================================================================
std::vector<std::string> GameManager::getInventory() const { return toVector(player.getInventory()); }
std::vector<std::string> GameManager::getClues() const { return toVector(player.getClues()); }
std::vector<std::string> GameManager::getActivityHistory() const { return toVector(history); }

void GameManager::log(const std::string& text) {
    history.insertAtEnd("[" + formatTime(elapsedSeconds()) + "] " + text);
}

ActionResult GameManager::notPlaying() const {
    if (hasWon()) return {false, "You already escaped! Start a new game to play again."};
    if (isGameOver()) return {false, "Game over - the time ran out. Restart to try again."};
    return {false, "The game has not started yet."};
}

std::string GameManager::roomName(int roomId) const {
    const Room* r = rooms.search(roomId);
    return r ? r->getName() : std::string("Unknown room");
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
