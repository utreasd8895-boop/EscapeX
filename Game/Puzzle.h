#pragma once
// ============================================================================
//  Puzzle.h - one puzzle record (stored in the HashTable by its ID)
// ============================================================================

#include <cctype>
#include <string>
#include <utility>

namespace game {

class Puzzle {
public:
    Puzzle() = default;
    Puzzle(int id, std::string title, std::string description, std::string answer,
           std::string hint, int roomId, std::string rewardItem = std::string(),
           bool numericAnswer = false)
        : id(id), title(std::move(title)), description(std::move(description)),
          answer(std::move(answer)), hint(std::move(hint)), roomId(roomId),
          rewardItem(std::move(rewardItem)), numeric(numericAnswer) {}

    // Case-insensitive, whitespace-trimmed comparison.
    bool checkAnswer(const std::string& attempt) const {
        return normalize(attempt) == normalize(answer);
    }

    const std::string& getHint() const { return hint; }
    void markSolved() { solved = true; }
    void reset() { solved = false; }

    int getId() const { return id; }
    const std::string& getTitle() const { return title; }
    const std::string& getDescription() const { return description; }
    int getRoomId() const { return roomId; }
    bool isSolved() const { return solved; }
    bool isNumeric() const { return numeric; }
    const std::string& getRewardItem() const { return rewardItem; }
    std::size_t answerLength() const { return normalize(answer).size(); }

    // trim + lowercase
    static std::string normalize(const std::string& text) {
        std::size_t begin = 0;
        std::size_t end = text.size();
        while (begin < end && std::isspace(static_cast<unsigned char>(text[begin]))) ++begin;
        while (end > begin && std::isspace(static_cast<unsigned char>(text[end - 1]))) --end;
        std::string result = text.substr(begin, end - begin);
        for (char& c : result) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        return result;
    }

    static bool isAllDigits(const std::string& text) {
        const std::string t = normalize(text);
        if (t.empty()) return false;
        for (char c : t)
            if (!std::isdigit(static_cast<unsigned char>(c))) return false;
        return true;
    }

private:
    int id = 0;
    std::string title;
    std::string description;
    std::string answer;
    std::string hint;
    int roomId = 0;
    std::string rewardItem;
    bool numeric = false;
    bool solved = false;
};

} // namespace game
