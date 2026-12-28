// SPDX-License-Identifier: GPL-3.0-or-later

// The design tokens: colours for light and dark, text styles, sizes and motion.

#ifndef THEME_H
#define THEME_H

#include <QColor>
#include <QFont>

class QWidget;

namespace Theme
{
enum Color {
    Canvas, Surface, Raised, Subtle, Hover, Active,
    Accent, AccentHover, AccentPressed, AccentWash,
    SuccessWash, WarningWash, DangerWash, InfoWash,
    DangerButton, DangerButtonHover, ControlOff,
    Line, InputLine, Focus, DangerLine,
    Text, TextSecondary, TextTertiary, OnAccent, TextAccent, Success, Warning, Danger, Info,
    Scrim,
    ColorCount
};

enum Type { Title, Heading, Body, BodyStrong, Small, SmallStrong, Mono };

/// Which colours to use. System follows the desktop.
enum Mode { System, Light, Dark };

/// The width of every hairline border. One pixel is louder than the content it separates.
constexpr qreal border = 0.7;

constexpr int fastMs = 120;  ///< hover, switches, and anything that leaves
constexpr int slowMs = 180;  ///< menus, dialogs and banners that appear

/// Installs the fonts, the style and the palette on the application. Later calls do nothing.
void install();

QColor color(Color c);
bool isDark();

Mode mode();
/// Changes the colours of every open window.
void setMode(Mode m);
/// The saved choice, System at first.
Mode savedMode();
void saveMode(Mode m);

/// @p type at the application's font size, so that a larger desktop font enlarges every style.
QFont font(Type type);

/// Gives @p w a text style that follows later font changes.
void setType(QWidget *w, Type type);
/// Gives the text of @p w a colour that follows light and dark.
void setTone(QWidget *w, Color c);

/// @p px of the design at the current font size.
int scaled(int px);

/// The width of the column at the left, which a large font must not let fill a small screen.
int sideWidth();

/// Does the desktop ask for no animation?
bool reducedMotion();
}

#endif
