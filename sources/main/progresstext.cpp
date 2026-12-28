// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Xavier Roche

#include <cmath>
#include <iterator>
#include <QLocale>
#include <QStringList>
#include "includes/progresstext.h"
#include "includes/translator.h"

QString byteCountText(qint64 bytes)
{
    static constexpr const char *units[] = {"B", "KiB", "MiB", "GiB", "TiB", "PiB"};
    QLocale locale;
    locale.setNumberOptions(QLocale::OmitGroupSeparator);
    double value = static_cast<double>(bytes);
    size_t unit = 0;

    while (value >= 1024 && unit + 1 < std::size(units)) {
        value /= 1024;
        unit++;
    }

    // Truncated, so that a file never seems complete before it is.
    return (unit == 0 ? QString::number(bytes) : locale.toString(std::floor(value * 10) / 10, 'f', 1)) + " " + units[unit];
}

QString elapsedTimeText(int seconds)
{
    const int parts[] = {seconds / 86400, seconds / 3600 % 24, seconds / 60 % 60, seconds % 60};
    static constexpr const char *units[] = {" d", " h", " min", " s"};
    QStringList text;

    for (size_t i = 0; i < std::size(parts); i++) {
        if (parts[i] > 0 || !text.isEmpty()) {
            text << QString::number(parts[i]) + units[i];
        }
    }

    // Two parts are enough to read: the seconds do not matter after an hour.
    return text.isEmpty() ? QString("0 s") : text.mid(0, 2).join(' ');
}

QString byteRateText(long rate)
{
    return byteCountText(rate) + "/s";
}

QString statusText(bool stopping, bool paused, bool blinkOn, bool parsing, int phase, const QString &shown)
{
    // A stopping mirror ends at once, so there is nothing left to press.
    if (stopping) {
        return QString();
    }

    if (paused) {
        return blinkOn ? cTranslator::translate(_PAUSED) : QString();
    }

    if (!parsing) {
        return cTranslator::translate(_RECFILES);
    }

    static constexpr int phases[] = {_PARSHTML, _TESTINGLINKS, _PURG, _LCACHE, _WAITTIME, _TRDATA};

    if (phase < 0 || phase >= static_cast<int>(sizeof(phases) / sizeof(phases[0]))) {
        return shown;
    }

    return cTranslator::translate(phases[phase]);
}
