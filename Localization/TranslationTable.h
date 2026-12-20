#pragma once
// Internal: the dictionary row type shared by I18n.cpp and Translations.cpp.

namespace i18n {

struct Entry {
    const char* key;
    const char* en;
    const char* ar;
};

extern const Entry kEntries[];
extern const int kEntryCount;

} // namespace i18n
