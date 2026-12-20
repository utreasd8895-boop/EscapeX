#pragma once
// ============================================================================
//  I18n.h - centralized English / Arabic localization.
//
//  * Every user-visible text has ONE key, e.g. "room.lab.name".
//  * All translations live in one dictionary: Localization/Translations.cpp.
//  * Lookups use our own ds::HashTable (key hash -> dictionary row).
//  * "%1", "%2", "%3" placeholders are filled by the t(...) overloads.
//  * Pure C++ (no Qt) so the game logic can translate its own messages.
// ============================================================================

#include <string>

namespace i18n {

enum class Language { English = 0, Arabic = 1 };

void setLanguage(Language language);
Language language();
bool isRightToLeft();
const char* languageCode();              // "en" / "ar"
Language languageFromCode(const std::string& code);

std::string t(const std::string& key);
std::string t(const std::string& key, const std::string& a1);
std::string t(const std::string& key, const std::string& a1, const std::string& a2);
std::string t(const std::string& key, const std::string& a1, const std::string& a2, const std::string& a3);

bool hasKey(const std::string& key);

// For tests: walk the dictionary.
int entryCount();
const char* keyAt(int index);
const char* englishAt(int index);
const char* arabicAt(int index);

} // namespace i18n
