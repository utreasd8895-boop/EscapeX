#pragma once
// ============================================================================
//  Room.h - a physical room (stored in a HashTable keyed by room ID).
//  Its interactive objects are kept in a manually implemented LinkedList.
//  Names, descriptions and clues are translation keys.
// ============================================================================

#include <string>
#include <utility>

#include "../DataStructures/LinkedList.h"
#include "../Localization/I18n.h"

namespace game {

struct RoomObject {
    int id = 0;
    std::string nameKey;
    std::string descriptionKey;   // shown when inspected
    std::string clueKey;          // discovered when inspected (empty = none)
    int requiredPuzzle = 0;       // puzzle that must be solved to take the item
    std::string itemKey;          // collectable item (empty = none)
    bool opensSortingChallenge = false;

    std::string name() const { return i18n::t(nameKey); }
    std::string description() const { return i18n::t(descriptionKey); }
};

class Room {
public:
    Room() = default;
    Room(int id, std::string nameKey, std::string descriptionKey, bool unlocked)
        : id(id), nameKey(std::move(nameKey)), descriptionKey(std::move(descriptionKey)), unlocked(unlocked) {}

    Room(Room&&) noexcept = default;
    Room& operator=(Room&&) noexcept = default;
    Room(const Room&) = delete;
    Room& operator=(const Room&) = delete;

    void unlock() { unlocked = true; }
    void lock() { unlocked = false; }
    bool isUnlocked() const { return unlocked; }

    int getId() const { return id; }
    std::string getName() const { return i18n::t(nameKey); }
    std::string getDescription() const { return i18n::t(descriptionKey); }
    const std::string& getNameKey() const { return nameKey; }

    void addObject(const RoomObject& object) { objects.insertAtEnd(object); }

    const RoomObject* findObject(int objectId) const {
        return objects.findIf([objectId](const RoomObject& o) { return o.id == objectId; });
    }

    const ds::LinkedList<RoomObject>& getObjects() const { return objects; }

private:
    int id = 0;
    std::string nameKey;
    std::string descriptionKey;
    bool unlocked = false;
    ds::LinkedList<RoomObject> objects;
};

} // namespace game
