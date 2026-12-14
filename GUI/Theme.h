#pragma once
// Shared colour palette for custom-painted widgets (the QSS uses the same values).

#include <QColor>

namespace theme {

inline QColor background() { return QColor(0x07, 0x0b, 0x16); }
inline QColor panel()      { return QColor(0x0f, 0x16, 0x29); }
inline QColor panelLight() { return QColor(0x16, 0x21, 0x3d); }
inline QColor border()     { return QColor(0x1e, 0x2a, 0x47); }
inline QColor grid()       { return QColor(0x13, 0x1c, 0x33); }
inline QColor cyan()       { return QColor(0x22, 0xd3, 0xee); }
inline QColor blue()       { return QColor(0x3b, 0x82, 0xf6); }
inline QColor purple()     { return QColor(0xa8, 0x55, 0xf7); }
inline QColor green()      { return QColor(0x34, 0xd3, 0x99); }
inline QColor red()        { return QColor(0xf8, 0x71, 0x71); }
inline QColor amber()      { return QColor(0xfb, 0xbf, 0x24); }
inline QColor text()       { return QColor(0xe2, 0xe8, 0xf0); }
inline QColor muted()      { return QColor(0x94, 0xa3, 0xb8); }

} // namespace theme
