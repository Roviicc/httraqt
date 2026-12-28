// SPDX-License-Identifier: GPL-3.0-or-later

#include "includes/mirrorlist.h"

#include <algorithm>
#include <QDir>
#include <QFileInfo>
#include <QLocale>

#include "includes/httraqt.h"
#include "includes/projectfiles.h"


MirrorInfo readMirror(const QString &dir)
{
    MirrorInfo m;
    m.name = QFileInfo(dir).fileName();
    m.dir = dir;

    const QString profile = projectProfile(dir);
    const bool cache = hasMirrorCache(dir) || hasMirrorCache(dir, "old");

    if (!profile.isEmpty() && QFileInfo(profile).size() > 0) {
        QStringList urls;

        for (const QString &line : HTTraQt::profileValue(dir, "CurrentUrl").split('\n')) {
            if (!line.trimmed().isEmpty()) {
                urls << line.trimmed();
            }
        }

        if (urls.isEmpty()) {
            const QString list = HTTraQt::profileValue(dir, "CurrentURLList").trimmed();

            if (!list.isEmpty()) {
                urls << QDir::toNativeSeparators(list);
            }
        }

        m.url = urls.value(0);
        m.moreUrls = qMax(0, int(urls.size()) - 1);
        m.category = HTTraQt::profileValue(dir, "Category").trimmed();
        m.state = cache ? MirrorInfo::Finished : MirrorInfo::NotStarted;
    } else {
        m.state = MirrorInfo::NoSettings;
    }

    // The engine's lock stays behind when the program ended in the middle of a mirror.
    if (cache && (QFileInfo::exists(dir + "/hts-cache/interrupted.lock") || QFileInfo::exists(dir + "/hts-in_progress.lock"))) {
        m.state = MirrorInfo::Interrupted;
    }

    for (const char *file : {"/hts-log.txt", "/hts-cache/new.zip", "/hts-cache/new.dat"}) {
        const QFileInfo info(dir + QLatin1String(file));

        if (info.exists()) {
            m.lastRun = info.lastModified();
            break;
        }
    }

    return m;
}


QList<MirrorInfo> listMirrors(const QString &baseDir)
{
    QList<MirrorInfo> found;

    if (baseDir.isEmpty()) {
        return found;
    }

    const QFileInfoList dirs = QDir(baseDir).entryInfoList(QDir::Dirs | QDir::NoSymLinks | QDir::NoDotAndDotDot, QDir::Name | QDir::IgnoreCase);

    for (const QFileInfo &d : dirs) {
        if (isProjectDir(ProjectRef{baseDir, d.fileName()})) {
            found << readMirror(baseDir + "/" + d.fileName());
        }
    }

    // Projects that never ran keep the order of their names, below the others.
    std::stable_sort(found.begin(), found.end(), [](const MirrorInfo & a, const MirrorInfo & b) {
        return a.lastRun.isValid() && (!b.lastRun.isValid() || a.lastRun > b.lastRun);
    });
    return found;
}


bool mirrorMatches(const MirrorInfo &mirror, const QString &text)
{
    for (const QString &word : text.split(' ', Qt::SkipEmptyParts)) {
        if (!mirror.name.contains(word, Qt::CaseInsensitive) && !mirror.url.contains(word, Qt::CaseInsensitive)
                && !mirror.category.contains(word, Qt::CaseInsensitive)) {
            return false;
        }
    }

    return true;
}


QString lastRunText(const QDateTime &when, const QDateTime &now)
{
    if (!when.isValid()) {
        return "-";
    }

    const QLocale locale;
    // Some locales write the seconds in the short form too.
    const QString format = locale.timeFormat(QLocale::ShortFormat).remove(":ss").remove(".ss");
    const QString time = locale.toString(when.time(), format);

    if (when.date() == now.date()) {
        return cTranslator::translate(_UI_TODAY).arg(time);
    }

    if (when.date() == now.date().addDays(-1)) {
        return cTranslator::translate(_UI_YESTERDAY).arg(time);
    }

    return locale.toString(when.date(), "d MMM yyyy");
}
