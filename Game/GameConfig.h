#pragma once
// ============================================================================
//  GameConfig.h - every tunable game constant lives here (one place).
// ============================================================================

namespace game {

// Total countdown in seconds (10 minutes). Change this one value to adjust.
constexpr int GAME_DURATION_SECONDS = 10 * 60;

// Room IDs (graph vertices + hash-table keys)
constexpr int ROOM_LAB = 1;
constexpr int ROOM_ARCHIVE = 2;
constexpr int ROOM_CONTROL = 3;
constexpr int ROOM_STORAGE = 4;

// Puzzle IDs (hash-table keys + progression-tree values)
constexpr int PUZZLE_LAB = 101;
constexpr int PUZZLE_ARCHIVE = 102;
constexpr int PUZZLE_FINAL = 103;

// Items
constexpr const char* ITEM_LAB_KEY = "Laboratory Key";
constexpr const char* ITEM_ACCESS_CARD = "Security Access Card";

} // namespace game
