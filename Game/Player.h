#pragma once
// ============================================================================
//  Player.h - player state. Inventory and clues are manual LinkedLists.
// ============================================================================

#include <string>
#include <utility>

#include "../DataStructures/LinkedList.h"

namespace game {

enum class GameStatus { NotStarted, Playing, Won, Lost };

class Player {
public:
    void reset(std::string playerName, int startRoom) {
        name = std::move(playerName);
        currentRoom = startRoom;
        inventory.clear();
        clues.clear();
        status = GameStatus::Playing;
    }

    // Returns false if the item is already owned (no duplicates).
    bool collectItem(const std::string& item) {
        if (hasItem(item)) return false;
        inventory.insertAtEnd(item);
        return true;
    }
    bool hasItem(const std::string& item) const { return inventory.contains(item); }
    bool removeItem(const std::string& item) { return inventory.deleteValue(item); }

    bool addClue(const std::string& clue) {
        if (hasClue(clue)) return false;
        clues.insertAtEnd(clue);
        return true;
    }
    bool hasClue(const std::string& clue) const { return clues.contains(clue); }
    bool removeClue(const std::string& clue) { return clues.deleteValue(clue); }

    const std::string& getName() const { return name; }
    int getCurrentRoom() const { return currentRoom; }
    void setCurrentRoom(int roomId) { currentRoom = roomId; }
    GameStatus getStatus() const { return status; }
    void setStatus(GameStatus s) { status = s; }

    const ds::LinkedList<std::string>& getInventory() const { return inventory; }
    const ds::LinkedList<std::string>& getClues() const { return clues; }

private:
    std::string name = "Agent";
    int currentRoom = 0;
    ds::LinkedList<std::string> inventory;
    ds::LinkedList<std::string> clues;
    GameStatus status = GameStatus::NotStarted;
};

} // namespace game
