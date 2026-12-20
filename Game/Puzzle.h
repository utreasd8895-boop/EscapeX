#pragma once
// ============================================================================
//  Puzzle.h - one puzzle record (stored in the HashTable by its ID).
//  Title, description and hint are translation keys; the getters return the
//  text in the current language.
// ============================================================================

#include <cctype>
#include <string>
#include <utility>

#include "../Localization/I18n.h"

namespace game {

class Puzzle {
public:
    Puzzle() = default;
    Puzzle(int id, std::string titleKey, std::string descriptionKey, std::string answer,
           std::string hintKey, int roomId, std::string rewardItemKey = std::string(),
           bool numericAnswer = false)
        : id(id), titleKey(std::move(titleKey)), descriptionKey(std::move(descriptionKey)),
          answer(std::move(answer)), hintKey(std::move(hintKey)), roomId(roomId),
          rewardItemKey(std::move(rewardItemKey)), numeric(numericAnswer) {}

    // Case-insensitive, whitespace-trimmed comparison.
    bool checkAnswer(const std::string& attempt) const {
        return normalize(attempt) == normalize(answer);
    }

    std::string getHint() const { return i18n::t(hintKey); }
    void markSolved() { solved = true; }
    void reset() { solved = false; }

    int getId() const { return id; }
    std::string getTitle() const { return i18n::t(titleKey); }
    std::string getDescription() const { return i18n::t(descriptionKey); }
    int getRoomId() const { return roomId; }
    bool isSolved() const { return solved; }
    bool isNumeric() const { return numeric; }
    const std::string& getRewardItem() const { return rewardItemKey; }   // item key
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
    std::string titleKey;
    std::string descriptionKey;
    std::string answer;
    std::string hintKey;
    int roomId = 0;
    std::string rewardItemKey;
    bool numeric = false;
    bool solved = false;
};

} // namespace game
