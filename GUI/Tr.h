#pragma once
// Qt helpers around the centralized dictionary (Localization/I18n.h).

#include <QString>

#include "Localization/I18n.h"

inline QString T(const char* key) { return QString::fromStdString(i18n::t(key)); }
inline QString T(const char* key, const QString& a1) {
    return QString::fromStdString(i18n::t(key, a1.toStdString()));
}
inline QString T(const char* key, const QString& a1, const QString& a2) {
    return QString::fromStdString(i18n::t(key, a1.toStdString(), a2.toStdString()));
}
inline QString T(const char* key, const QString& a1, const QString& a2, const QString& a3) {
    return QString::fromStdString(i18n::t(key, a1.toStdString(), a2.toStdString(), a3.toStdString()));
}
inline QString N(long long v) { return QString::number(v); }
inline QString qs(const std::string& s) { return QString::fromStdString(s); }
