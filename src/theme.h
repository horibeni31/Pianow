#ifndef THEME_H
#define THEME_H
#include <QColor>

class QApplication;

// Colors for the hand-painted widgets. Regular widgets are styled in
// resources/style.qss, keep the two in step.
namespace Theme {
const QColor PAPER(0xF7, 0xF7, 0xF4);
const QColor INK(0x1B, 0x1C, 0x20);
const QColor STAFF_LINE(0x8A, 0x8C, 0x94);
const QColor IVORY(0xF1, 0xF0, 0xEA);
const QColor KEY_EDGE(0xB4, 0xB4, 0xB0);
const QColor FELT(0x8E, 0x23, 0x33);
const QColor PRESSED(0x5B, 0x8D, 0xEF);
const QColor CORRECT(0x1F, 0x9D, 0x69);
const QColor WRONG(0xE0, 0x4F, 0x2F);

void apply(QApplication &app);
} // namespace Theme

#endif
