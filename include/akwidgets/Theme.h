#pragma once

// The dark theme of the GUI. Widgets take their colours from the palette; the colours that carry a meaning (a state,
// a verdict, an event) live here, so that all of them stay readable on the dark background.

#include <QAbstractButton>
#include <QApplication>
#include <QColor>
#include <QPalette>
#include <QStyleHints>


namespace akwidgets::theme {

inline QColor ok() { return {0x5c, 0xc9, 0x7b}; }
inline QColor warning() { return {0xe8, 0xa8, 0x3a}; }
inline QColor bad() { return {0xf0, 0x62, 0x62}; }
inline QColor muted() { return {0x9a, 0x9a, 0x9a}; }
inline QColor info() { return {0x6c, 0xb2, 0xf0}; }

// Radio direction indicators: transmit is red, receive is green.
inline QColor tx() { return bad(); }
inline QColor rx() { return ok(); }

// The background of a status bar field whose socket is connected; the palette text stays readable on it.
inline QColor connected_background() { return {0x1f, 0x6b, 0x3a}; }

// The clock field of the status bar: grey without a time, green when synchronised, light blue when set by hand,
// yellow when it was synchronised but no longer follows its source.
inline QColor clock_not_set_background() { return {0x4a, 0x4d, 0x52}; }
inline QColor clock_synced_background() { return connected_background(); }
inline QColor clock_warning_background() { return warning(); }
inline QColor clock_manual_background() { return info(); }
inline QColor clock_warning_text() { return {0x1e, 0x1f, 0x22}; }  // also on the manual background

// The buttons of the sockets: grey off, green on (connected_background), yellow while connecting, red when it failed.
inline constexpr int socket_plate_margin{1};
inline QColor socket_off_background() { return {0x45, 0x48, 0x4d}; }
inline QColor socket_connecting_background() { return warning(); }
inline QColor socket_failed_background() { return {0x8c, 0x2a, 0x2a}; }
inline QColor socket_busy_background() { return {0x1c, 0x4f, 0x82}; }
inline QColor socket_text() { return {0xf0, 0xf0, 0xf0}; }

// The action a page is for, and an action that is hard to undo. Only the enabled look changes: Disabled stays as the palette has it.
inline void paint_button(QAbstractButton* button, const QColor& colour) {
    QPalette palette{button->palette()};
    for (const QPalette::ColorGroup group : {QPalette::Active, QPalette::Inactive}) {
        palette.setColor(group, QPalette::Button, colour);
        palette.setColor(group, QPalette::ButtonText, QColor{0xff, 0xff, 0xff});
    }
    button->setPalette(palette);
}
// Darker than they look: Fusion lightens the colour of a button, and the white text has to stay readable on the result.
inline void mark_primary(QAbstractButton* button) { paint_button(button, QColor{0x1c, 0x4f, 0x82}); }
inline void mark_danger(QAbstractButton* button) { paint_button(button, QColor{0x7d, 0x22, 0x22}); }

// The two traces of a signal: I and Q.
inline QColor trace_i() { return {0x4f, 0xa3, 0xe0}; }
inline QColor trace_q() { return {0xff, 0x9f, 0x40}; }

// Call before the first window is created: the plot reads the palette once, in its constructor.
inline void apply() {
    QApplication::setStyle(QStringLiteral("Fusion"));  // the native Windows styles do not follow the whole palette
    QGuiApplication::styleHints()->setColorScheme(Qt::ColorScheme::Dark);  // also the title bar of the windows

    const QColor text{0xe6, 0xe6, 0xe6};
    const QColor disabled_text{0x7a, 0x7a, 0x7a};
    const QColor accent{0x35, 0x72, 0xad};  // white text on it: 5:1

    QPalette palette;
    palette.setColor(QPalette::Window, QColor{0x2b, 0x2d, 0x30});
    palette.setColor(QPalette::WindowText, text);
    palette.setColor(QPalette::Base, QColor{0x1e, 0x1f, 0x22});
    palette.setColor(QPalette::AlternateBase, QColor{0x26, 0x28, 0x2b});
    palette.setColor(QPalette::Text, text);
    palette.setColor(QPalette::PlaceholderText, QColor{0x8a, 0x8a, 0x8a});
    palette.setColor(QPalette::Button, QColor{0x2b, 0x2d, 0x30});  // Fusion lightens it, also for the page of a tab
    palette.setColor(QPalette::ButtonText, text);
    palette.setColor(QPalette::BrightText, QColor{0xff, 0xff, 0xff});
    palette.setColor(QPalette::ToolTipBase, QColor{0x2b, 0x2d, 0x30});
    palette.setColor(QPalette::ToolTipText, text);
    palette.setColor(QPalette::Link, info());
    palette.setColor(QPalette::LinkVisited, QColor{0xb0, 0x9a, 0xe6});
    palette.setColor(QPalette::Highlight, accent);
    palette.setColor(QPalette::HighlightedText, QColor{0xff, 0xff, 0xff});
    palette.setColor(QPalette::Accent, accent);
    palette.setColor(QPalette::Light, QColor{0x55, 0x58, 0x5c});
    palette.setColor(QPalette::Midlight, QColor{0x3a, 0x3d, 0x41});  // the grid of the timeline
    palette.setColor(QPalette::Mid, QColor{0x6e, 0x71, 0x75});       // the axes of the plots
    palette.setColor(QPalette::Dark, QColor{0x1a, 0x1b, 0x1d});
    palette.setColor(QPalette::Shadow, QColor{0x0e, 0x0e, 0x0f});
    for (const QPalette::ColorRole role : {QPalette::WindowText, QPalette::Text, QPalette::ButtonText, QPalette::HighlightedText}) {
        palette.setColor(QPalette::Disabled, role, disabled_text);
    }
    palette.setColor(QPalette::Disabled, QPalette::Highlight, QColor{0x44, 0x47, 0x4b});
    QApplication::setPalette(palette);

    // The title of a group stands out from the fields inside. A font on the group passes to its children, so they take it back.
    qApp->setStyleSheet(QStringLiteral("QGroupBox { font-weight: bold; } QGroupBox QWidget { font-weight: normal; }"));
}

}  // namespace akwidgets::theme
