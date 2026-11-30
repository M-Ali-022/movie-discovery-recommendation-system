#ifndef THEME_H
#define THEME_H

#include <QString>

// One place for the dark "streaming" look: near-black background, red accents,
// rounded panels and poster-style cards. Every widget picks this up through
// the application-wide style sheet set in main.cpp.
namespace Theme {

inline QString styleSheet() {
    return QString::fromUtf8(R"CSS(
QWidget {
    background-color: #141414;
    color: #ffffff;
    font-family: "Segoe UI", "Helvetica Neue", Arial, sans-serif;
    font-size: 14px;
}
QLabel { background: transparent; }
QWidget#transparent, QStackedWidget { background: transparent; }

QLabel#brand      { color: #e50914; font-size: 22px; font-weight: 800; }
QLabel#heading    { font-size: 26px; font-weight: 700; }
QLabel#subtitle   { color: #b3b3b3; font-size: 13px; }
QLabel#sectionTitle { font-size: 16px; font-weight: 600; }
QLabel#muted      { color: #b3b3b3; font-size: 12px; }
QLabel#cardTitle  { font-size: 14px; font-weight: 600; }
QLabel#error      { color: #ff6b6b; font-size: 13px; }
QLabel#pill {
    background-color: #0f2b1d;
    color: #46d369;
    border-radius: 11px;
    padding: 4px 12px;
    font-size: 12px;
}

QFrame#panel { background-color: #1f1f1f; border-radius: 10px; }
QFrame#card  { background: transparent; }

QLineEdit, QComboBox, QSpinBox, QDoubleSpinBox {
    background-color: #2b2b2b;
    border: 1px solid #333333;
    border-radius: 6px;
    padding: 8px 10px;
    color: #ffffff;
    selection-background-color: #b20710;
}
QLineEdit:focus, QComboBox:focus, QSpinBox:focus, QDoubleSpinBox:focus {
    border: 1px solid #e50914;
}
QComboBox::drop-down { border: none; width: 28px; }
QComboBox QAbstractItemView {
    background-color: #2b2b2b;
    color: #ffffff;
    selection-background-color: #b20710;
    border: 1px solid #333333;
    outline: 0;
}

QPushButton {
    background-color: #2b2b2b;
    color: #ffffff;
    border: none;
    border-radius: 6px;
    padding: 9px 18px;
    font-weight: 600;
}
QPushButton:hover    { background-color: #3a3a3a; }
QPushButton:disabled { background-color: #222222; color: #777777; }
QPushButton[role="primary"]       { background-color: #b20710; }
QPushButton[role="primary"]:hover { background-color: #e50914; }

QTabWidget::pane { border: none; }
QTabBar { qproperty-drawBase: 0; }
QTabBar::tab {
    background: transparent;
    color: #b3b3b3;
    padding: 10px 16px;
    font-weight: 600;
    border-bottom: 2px solid transparent;
}
QTabBar::tab:selected { color: #ffffff; border-bottom: 2px solid #e50914; }
QTabBar::tab:hover    { color: #ffffff; }

QScrollArea { border: none; background: transparent; }
QScrollBar:vertical { background: #141414; width: 10px; margin: 0; }
QScrollBar::handle:vertical { background: #3a3a3a; border-radius: 5px; min-height: 30px; }
QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }

QListWidget {
    background-color: #1f1f1f;
    border: none;
    outline: 0;
}
QListWidget::item { padding: 7px 8px; border-radius: 5px; }
QListWidget::item:hover    { background-color: #2b2b2b; }
QListWidget::item:selected { background-color: #b20710; color: #ffffff; }

QPlainTextEdit {
    background-color: #1f1f1f;
    border: 1px solid #333333;
    border-radius: 8px;
    padding: 10px;
    color: #ffffff;
}

QDialog { background-color: #181818; }
QStatusBar { color: #b3b3b3; }
QToolTip { background-color: #2b2b2b; color: #ffffff; border: 1px solid #444444; }
)CSS");
}

}  // namespace Theme

#endif
