#pragma once
// ============================================================================
//  CorruptedRecords.h - data for "The Corrupted Records" sorting challenge.
//
//  Each record has an ID, a priority and a timestamp, plus one character of a
//  hidden message. The records were written in time order, so sorting them by
//  TIMESTAMP puts the characters back in order and reveals the safe word.
// ============================================================================

#include <string>

#include "../Algorithms/Sorting.h"

namespace game {

constexpr int RECORD_COUNT = 11;
constexpr const char* RECORDS_MESSAGE = "SAFE=FTDBQF";   // 11 characters

// Fills out[0..n) with shuffled records. When `message` is not null, record k
// (in time order) carries message[k]. Priorities repeat on purpose (duplicates).
void generateRecords(sorting::Record* out, int n, unsigned int seed, const char* message);

// Reads the fragment characters left -> right.
std::string readFragments(const sorting::Record* records, int n);

// True when `b` contains exactly the records of `a` (same IDs, same fields).
bool sameRecords(const sorting::Record* a, const sorting::Record* b, int n);

// "09:05" for 545 minutes.
std::string formatTimestamp(int minutes);

} // namespace game
