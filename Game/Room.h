#pragma once
// ============================================================================
//  Room.h - a physical room (stored in a HashTable keyed by room ID).
//  Its interactive objects are kept in a manually implemented LinkedList.
// ============================================================================

#include <string>
#include <utility>

#include "../DataStructures/LinkedList.h"

namespace game {

struct RoomObject {
    int id = 0;
    std::string name;
    std::string description;   // shown when inspected
    std::string clue;          // discovered when inspected (empty = none)
    int requiredPuzzle = 0;    // puzzle that must be solved to take the item
    std::string item;          // collectable item (empty = none)
};

class Room {
public:
    Room() = default;
    Room(int id, std::string name, std::string description, bool unlocked)
        : id(id), name(std::move(name)), description(std::move(description)), unlocked(unlocked) {}

    Room(Room&&) noexcept = default;
    Room& operator=(Room&&) noexcept = default;
    Room(const Room&) = delete;
    Room& operator=(const Room&) = delete;

    void unlock() { unlocked = true; }
    void lock() { unlocked = false; }
    bool isUnlocked() const { return unlocked; }

    int getId() const { return id; }
    const std::string& getName() const { return name; }
    const std::string& getDescription() const { return description; }

    void addObject(const RoomObject& object) { objects.insertAtEnd(object); }

    const RoomObject* findObject(int objectId) const {
        return objects.findIf([objectId](const RoomObject& o) { return o.id == objectId; });
    }

    const ds::LinkedList<RoomObject>& getObjects() const { return objects; }

private:
    int id = 0;
    std::string name;
    std::string description;
    bool unlocked = false;
    ds::LinkedList<RoomObject> objects;
};

} // namespace game
