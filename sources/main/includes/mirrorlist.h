// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef MIRRORLIST_H
#define MIRRORLIST_H

#include <QDateTime>
#include <QList>
#include <QString>

/// What the Mirrors page shows for one project.
struct MirrorInfo {
    /// Running, Paused and Scheduled come from the window, not from the folder.
    enum State { Finished, Interrupted, NotStarted, NoSettings, Running, Paused, Scheduled };

    QString name;
    QString dir;
    QString url;       ///< the first saved address, or ""
    int moreUrls = 0;  ///< how many addresses follow it
    QString category;
    State state = NotStarted;
    QDateTime lastRun; ///< invalid when the project never ran
};

/// Reads the project folder @p dir.
MirrorInfo readMirror(const QString &dir);

/// Lists the projects in @p baseDir, the last one that ran first.
QList<MirrorInfo> listMirrors(const QString &baseDir);

/// Does @p mirror match the search text @p text in its name, address or category? Each word must match.
bool mirrorMatches(const MirrorInfo &mirror, const QString &text);

/// Returns "Today, 09:12", "Yesterday, 18:40" or a date, for a run at @p when seen at @p now. Returns "-" for an invalid @p when.
QString lastRunText(const QDateTime &when, const QDateTime &now);

#endif
