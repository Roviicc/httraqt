// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Xavier Roche

#include <cstdio>
#include <QLocale>
#include "check.h"
#include "progresstext.h"
#include "translator.h"

static void expectText(const QString &got, const char *want)
{
    if (got != QLatin1String(want)) {
        std::printf("FAIL: got \"%s\", want \"%s\"\n", qPrintable(got), want);
        failures++;
    }
}

int main()
{
    expectText(byteCountText(999), "999 B");
    expectText(byteCountText(1000), "1000 B");
    expectText(byteCountText(1023), "1023 B");
    expectText(byteCountText(1024), "1.0 KiB");
    expectText(byteCountText(1000000), "976.5 KiB");
    expectText(byteCountText(1024 * 1024 - 1), "1023.9 KiB"); // truncated, not rounded
    expectText(byteCountText(1024 * 1024), "1.0 MiB");
    expectText(byteCountText(512 * 1024), "512.0 KiB");
    expectText(byteCountText(1536 * 1024), "1.5 MiB");
    expectText(byteCountText(5LL * 1024 * 1024 * 1024), "5.0 GiB");

    expectText(elapsedTimeText(0), "0 s");
    expectText(elapsedTimeText(45), "45 s");
    expectText(elapsedTimeText(3723), "1 h 2 min");
    expectText(elapsedTimeText(90061), "1 d 1 h");

    expectText(byteRateText(500), "500 B/s");
    expectText(byteRateText(12595), "12.2 KiB/s");
    expectText(byteRateText(3 * 1024 * 1024), "3.0 MiB/s");

    // The decimal mark follows the user's locale.
    const QLocale before;
    QLocale::setDefault(QLocale(QLocale::German));
    expectText(byteCountText(1536 * 1024), "1,5 MiB");
    QLocale::setDefault(before);

    const QString shown = "shown before";
    const auto tr = cTranslator::translate;

    // A stop wins over every other state.
    expect(statusText(true, false, false, false, 0, shown).isEmpty(), "stopping shows nothing");
    expect(statusText(true, false, false, true, 3, shown).isEmpty(), "stopping during phase 3 shows nothing");
    expect(statusText(true, true, true, true, 1, shown).isEmpty(), "stopping hides the pause");

    expect(statusText(false, true, true, false, 0, shown) == tr(_PAUSED), "paused, blink on: says paused");
    expect(statusText(false, true, false, false, 0, shown).isEmpty(), "paused, blink off: empty");
    expect(statusText(false, true, false, true, 3, shown).isEmpty(), "paused, blink off, parsing: empty");
    expect(statusText(false, true, true, true, 3, shown) == tr(_PAUSED), "the pause wins over the parse");

    expect(statusText(false, false, false, false, 0, shown) == tr(_RECFILES), "not parsing: receiving files");
    expect(statusText(false, false, true, false, 4, shown) == tr(_RECFILES), "not parsing ignores the phase and the blink");

    // hts_is_testing() phases, as httrack-library.h names them.
    expect(statusText(false, false, false, true, 0, shown) == tr(_PARSHTML), "phase 0: parsing HTML");
    expect(statusText(false, false, false, true, 1, shown) == tr(_TESTINGLINKS), "phase 1: testing links");
    expect(statusText(false, false, false, true, 2, shown) == tr(_PURG), "phase 2: purging");
    expect(statusText(false, false, false, true, 3, shown) == tr(_LCACHE), "phase 3: loading the cache");
    expect(statusText(false, false, false, true, 4, shown) == tr(_WAITTIME), "phase 4: waiting for the start time");
    expect(statusText(false, false, false, true, 5, shown) == tr(_TRDATA), "phase 5: transferring data");
    expect(statusText(false, false, false, true, 6, shown) == shown, "an unknown phase keeps the shown text");
    expect(statusText(false, false, false, true, -1, shown) == shown, "a negative phase keeps the shown text");

    return exitCode();
}
