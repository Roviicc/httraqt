// SPDX-License-Identifier: GPL-3.0-or-later

#include "includes/theme.h"

#include <QApplication>
#include <QEvent>
#include <QFontDatabase>
#include <QFontInfo>
#include <QPalette>
#include <QScreen>
#include <QSettings>
#include <QStyle>
#include <QStyleHints>
#include <QToolTip>
#include <QVariant>
#include <QWidget>

#include "includes/appstyle.h"
#include "includes/usersettings.h"

namespace
{
struct Pair {
    QRgb light;
    QRgb dark;
};

// In the order of Theme::Color.
const Pair colors[Theme::ColorCount] = {
    {0xfff4f4f5, 0xff08080a}, // Canvas
    {0xffffffff, 0xff0f0f10}, // Surface
    {0xffffffff, 0xff171718}, // Raised
    {0xfffafafa, 0xff171718}, // Subtle
    {0xffededef, 0xff1c1c1e}, // Hover
    {0xffe4e4e7, 0xff242427}, // Active
    {0xff4f56b3, 0xff6068c8}, // Accent
    {0xff434a9f, 0xff6f77d4}, // AccentHover
    {0xff393f8a, 0xff545cb8}, // AccentPressed
    {0xffeeeffa, 0xff1d1e33}, // AccentWash
    {0xffecfdf3, 0xff10271a}, // SuccessWash
    {0xfffff8e6, 0xff2b2210}, // WarningWash
    {0xfffff0f0, 0xff331719}, // DangerWash
    {0xffedf4ff, 0xff14233b}, // InfoWash
    {0xffc62a2f, 0xffc62a2f}, // DangerButton
    {0xffa82226, 0xffa82226}, // DangerButtonHover
    {0xff8f8f99, 0xff6b6b74}, // ControlOff
    {0xffe4e4e7, 0xff27272a}, // Line
    {0xff8f8f99, 0xff6b6b74}, // InputLine
    {0xff4f56b3, 0xffa3a9ee}, // Focus
    {0xffc62a2f, 0xffff8a8a}, // DangerLine
    {0xff18181b, 0xfff4f4f5}, // Text
    {0xff52525b, 0xffa1a1aa}, // TextSecondary
    {0xff64646d, 0xff8b8b95}, // TextTertiary
    {0xffffffff, 0xffffffff}, // OnAccent
    {0xff4f56b3, 0xffa3a9ee}, // TextAccent
    {0xff15803d, 0xff4ade80}, // Success
    {0xff8a5300, 0xfffbbf24}, // Warning
    {0xffb42328, 0xffff8a8a}, // Danger
    {0xff1d64d8, 0xff7db1ff}, // Info
    {0x3d000000, 0x80000000}, // Scrim
};

const char typeKey[] = "textStyle";
const char toneKey[] = "textTone";
const char modeKey[] = "Theme";

Theme::Mode chosen = Theme::System;
bool desktopDark = false;
bool installed = false;

bool readDesktopDark()
{
#if QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
    return QGuiApplication::styleHints()->colorScheme() == Qt::ColorScheme::Dark;
#else
    const QPalette p = QGuiApplication::palette();
    return p.color(QPalette::Window).lightness() < p.color(QPalette::WindowText).lightness();
#endif
}

QPalette makePalette()
{
    using namespace Theme;
    QPalette p;
    const auto set = [&p](QPalette::ColorRole role, Color c) {
        p.setColor(role, color(c));
    };
    set(QPalette::Window, Surface);
    set(QPalette::WindowText, Text);
    set(QPalette::Base, Raised);
    set(QPalette::AlternateBase, Subtle);
    set(QPalette::Text, Text);
    set(QPalette::Button, Raised);
    set(QPalette::ButtonText, Text);
    set(QPalette::BrightText, OnAccent);
    set(QPalette::ToolTipBase, Raised);
    set(QPalette::ToolTipText, Text);
    set(QPalette::PlaceholderText, TextTertiary);
    set(QPalette::Highlight, Accent);
    set(QPalette::HighlightedText, OnAccent);
    set(QPalette::Link, TextAccent);
    set(QPalette::LinkVisited, TextAccent);
    set(QPalette::Light, Raised);
    set(QPalette::Midlight, Hover);
    set(QPalette::Mid, Line);
    set(QPalette::Dark, InputLine);
    set(QPalette::Shadow, InputLine);

    for (QPalette::ColorRole role : {QPalette::WindowText, QPalette::Text, QPalette::ButtonText}) {
        p.setColor(QPalette::Disabled, role, color(ControlOff));
    }

    p.setColor(QPalette::Inactive, QPalette::Highlight, color(Accent));
    return p;
}

void applyTone(QWidget *w, Theme::Color c)
{
    QPalette p = w->palette();

    for (QPalette::ColorRole role : {QPalette::WindowText, QPalette::Text, QPalette::ButtonText}) {
        p.setColor(QPalette::Active, role, Theme::color(c));
        p.setColor(QPalette::Inactive, role, Theme::color(c));
        p.setColor(QPalette::Disabled, role, Theme::color(Theme::ControlOff));
    }

    w->setPalette(p);
}

void refreshAll()
{
    for (QWidget *w : QApplication::allWidgets()) {
        const QVariant type = w->property(typeKey);
        const QVariant tone = w->property(toneKey);

        if (type.isValid()) {
            w->setFont(Theme::font(static_cast<Theme::Type>(type.toInt())));
        }

        if (tone.isValid()) {
            applyTone(w, static_cast<Theme::Color>(tone.toInt()));
        }

        w->update();
    }
}

void applyColors()
{
    QApplication::setPalette(makePalette());
    QToolTip::setPalette(makePalette());
    refreshAll();
}

// Follows a font or colour change of the desktop.
class Watcher : public QObject
{
    public:
        using QObject::QObject;

    protected:
        bool eventFilter(QObject *watched, QEvent *event) override
        {
            if (watched == qApp && event->type() == QEvent::ApplicationFontChange) {
                refreshAll();
            }

            return QObject::eventFilter(watched, event);
        }
};
}


void Theme::install()
{
    if (installed) {
        return;
    }

    installed = true;
    desktopDark = readDesktopDark();
    chosen = savedMode();

    for (const char *file : {"Regular", "Medium", "SemiBold"}) {
        if (QFontDatabase::addApplicationFont(QString(":/fonts/Inter-%1.otf").arg(QLatin1String(file))) < 0) {
            qWarning("httraqt: the bundled font Inter-%s could not be loaded", file);
        }
    }

    // Keep a desktop font that the user made larger, else use the size of the design.
    const int desktop = QFontInfo(QApplication::font()).pixelSize();
    QFont app("Inter");
    app.setPixelSize(desktop > 16 ? desktop : 13);
    QApplication::setFont(app);

    QApplication::setStyle(new AppStyle);
    applyColors();
    qApp->installEventFilter(new Watcher(qApp));

#if QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
    QObject::connect(QGuiApplication::styleHints(), &QStyleHints::colorSchemeChanged, qApp, [] {
        desktopDark = readDesktopDark();
        applyColors();
    });
#endif
}


bool Theme::isDark()
{
    return chosen == Dark || (chosen == System && desktopDark);
}


QColor Theme::color(Color c)
{
    return QColor::fromRgba(isDark() ? colors[c].dark : colors[c].light);
}


Theme::Mode Theme::mode()
{
    return chosen;
}


void Theme::setMode(Mode m)
{
    if (m == chosen) {
        return;
    }

    chosen = m;
    applyColors();
}


Theme::Mode Theme::savedMode()
{
    const QString saved = userSettings().value(modeKey).toString();
    return saved == "dark" ? Dark : saved == "light" ? Light : System;
}


void Theme::saveMode(Mode m)
{
    userSettings().setValue(modeKey, m == Dark ? "dark" : m == Light ? "light" : "system");
}


int Theme::scaled(int px)
{
    const int body = QFontInfo(QApplication::font()).pixelSize();
    return qMax(px, qRound(px * body / 13.0));
}


int Theme::sideWidth()
{
    const QScreen *screen = QGuiApplication::primaryScreen();
    const int most = screen != nullptr ? screen->availableGeometry().width() * 22 / 100 : QWIDGETSIZE_MAX;
    return qMax(qMin(scaled(220), most), 160);
}


QFont Theme::font(Type type)
{
    QFont f = QApplication::font();
    int px = 13;

    switch (type) {
        case Title:
            px = 22;
            f.setWeight(QFont::Medium);
            f.setLetterSpacing(QFont::PercentageSpacing, 99);
            break;

        case Heading:
            px = 15;
            f.setWeight(QFont::DemiBold);
            break;

        case Body:
            break;

        case BodyStrong:
            f.setWeight(QFont::Medium);
            break;

        case Small:
            px = 12;
            break;

        case SmallStrong:
            px = 12;
            f.setWeight(QFont::Medium);
            break;

        case Mono:
            f = QFontDatabase::systemFont(QFontDatabase::FixedFont);
            f.setStyleHint(QFont::Monospace);
            px = 12;
            break;
    }

    const int body = QFontInfo(QApplication::font()).pixelSize();
    f.setPixelSize(qMax(9, qRound(px * body / 13.0)));
    return f;
}


void Theme::setType(QWidget *w, Type type)
{
    w->setProperty(typeKey, int(type));
    w->setFont(font(type));
}


void Theme::setTone(QWidget *w, Color c)
{
    w->setProperty(toneKey, int(c));
    applyTone(w, c);
}


bool Theme::reducedMotion()
{
    return QApplication::style()->styleHint(QStyle::SH_Widget_Animation_Duration) == 0;
}
