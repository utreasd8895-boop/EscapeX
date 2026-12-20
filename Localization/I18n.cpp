#include "I18n.h"

#include "../DataStructures/HashTable.h"
#include "TranslationTable.h"

namespace i18n {

namespace {

Language current = Language::English;

// FNV-1a hash of the key, folded to a positive int for ds::HashTable.
int hashKey(const char* s) {
    unsigned int h = 2166136261u;
    for (; *s; ++s) {
        h ^= static_cast<unsigned char>(*s);
        h *= 16777619u;
    }
    return static_cast<int>(h & 0x7fffffffu);
}

// hash(key) -> row index. Built once, on first use.
const ds::HashTable<int>& index() {
    static ds::HashTable<int>* table = [] {
        auto* t = new ds::HashTable<int>(1021);
        for (int i = 0; i < kEntryCount; ++i) t->insert(hashKey(kEntries[i].key), i);
        return t;
    }();
    return *table;
}

int find(const std::string& key) {
    const int* row = index().search(hashKey(key.c_str()));
    if (row && key == kEntries[*row].key) return *row;
    // Extremely rare: two keys with the same 31-bit hash -> linear fallback.
    for (int i = 0; i < kEntryCount; ++i)
        if (key == kEntries[i].key) return i;
    return -1;
}

std::string fill(std::string text, const std::string* args, int count) {
    for (int i = 0; i < count; ++i) {
        const std::string marker = "%" + std::to_string(i + 1);
        std::size_t pos = 0;
        while ((pos = text.find(marker, pos)) != std::string::npos) {
            text.replace(pos, marker.size(), args[i]);
            pos += args[i].size();
        }
    }
    return text;
}

} // namespace

void setLanguage(Language language) { current = language; }
Language language() { return current; }
bool isRightToLeft() { return current == Language::Arabic; }
const char* languageCode() { return current == Language::Arabic ? "ar" : "en"; }
Language languageFromCode(const std::string& code) {
    return code == "ar" ? Language::Arabic : Language::English;
}

std::string t(const std::string& key) {
    const int row = find(key);
    if (row < 0) return key;                       // missing key -> visible
    const char* text = current == Language::Arabic ? kEntries[row].ar : kEntries[row].en;
    if (text == nullptr || *text == '\0') text = kEntries[row].en;
    return text;
}

std::string t(const std::string& key, const std::string& a1) {
    const std::string args[] = {a1};
    return fill(t(key), args, 1);
}
std::string t(const std::string& key, const std::string& a1, const std::string& a2) {
    const std::string args[] = {a1, a2};
    return fill(t(key), args, 2);
}
std::string t(const std::string& key, const std::string& a1, const std::string& a2, const std::string& a3) {
    const std::string args[] = {a1, a2, a3};
    return fill(t(key), args, 3);
}

bool hasKey(const std::string& key) { return find(key) >= 0; }
int entryCount() { return kEntryCount; }
const char* keyAt(int i) { return kEntries[i].key; }
const char* englishAt(int i) { return kEntries[i].en; }
const char* arabicAt(int i) { return kEntries[i].ar; }

} // namespace i18n
