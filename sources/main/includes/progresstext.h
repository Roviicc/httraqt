// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Xavier Roche

#ifndef PROGRESSTEXT_H
#define PROGRESSTEXT_H

#include <QString>

/// Returns a byte count with its unit, for example "512.0 KiB".
QString byteCountText(qint64 bytes);

/// Returns the elapsed time as the progress page shows it, for example "1 h 2 min".
QString elapsedTimeText(int seconds);

/// Returns bytes per second with their unit, for example "12.2 KiB/s".
QString byteRateText(long rate);

/// Returns the progress page's status line. @p blinkOn is the visible half of the paused blink.
/// @p phase is hts_is_testing() while @p parsing. An unknown phase keeps @p shown.
QString statusText(bool stopping, bool paused, bool blinkOn, bool parsing, int phase, const QString &shown);

#endif
