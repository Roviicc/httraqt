/***************************************************************************
 * C++ Implementation:                                                     *
 * Copyright (C) 2012-2017 by Eduard Kalinowski                            *
 * Germany, Lower Saxony, Hanover                                          *
 * eduard_kalinowski@yahoo.de                                              *
 *                                                                         *
 * HTTraQt is free software; may be distributed and/or modified under the  *
 * terms of the GNU General Public License version 3 as published by the   *
 * Free Software Foundation and appearing in the file LICENSE_GPLv3        *
 * included in the packaging of this file.                                 *
 *                                                                         *
 * This program is distributed in the hope that it will be useful,         *
 * but WITHOUT ANY WARRANTY; without even the implied warranty of          *
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the           *
 * GNU General Public License for more details.                            *
 *                                                                         *
 * You should have received a copy of the GNU Lesser General Public        *
 * License along with HTTraQt. If not, see  http://www.gnu.org/licenses    *
 ***************************************************************************/


#include <QDir>
#include <QFile>
#include <QHBoxLayout>
#include <QMessageBox>
#include <QRegularExpression>
#include <QTabWidget>
#include <QTableWidget>
#include <QUrl>
#include <QVBoxLayout>

#include "includes/httraqt.h"
#include "includes/FinalTab.h"
#include "includes/MirrorHead.h"
#include "includes/MirrorsPage.h"
#include "includes/ProgressTab.h"
#include "includes/progresstext.h"
#include "includes/uikit.h"


FinalTab::FinalTab(QWidget *parent, Qt::WindowFlags fl)
    : QWidget(parent, fl)
{
    this->mainWindow = static_cast<HTTraQt*>(parent);
    setObjectName("FinalTab");

    head = new MirrorHead(this);
    modifyButton = makeButton(head, ButtonKind::Ghost, "settings");
    folderButton = makeButton(head, ButtonKind::Outline, "folder-open");
    updateButton = makeButton(head, ButtonKind::Outline, "refresh");
    label4 = makeButton(head->banner);
    continueButton = makeButton(head->banner);
    limitsButton = makeButton(head->banner);
    againButton = makeButton(head->banner);
    label1176 = head->banner->textLabel();

    const QList<QPair<QWidget *, const char *> > names = {{modifyButton, "modifyButton"}, {folderButton, "folderButton"}, {updateButton, "updateButton"},
        {label4, "label4"}, {continueButton, "continueButton"}, {limitsButton, "limitsButton"}, {againButton, "againButton"}, {label1176, "label1176"}
    };

    for (const QPair<QWidget *, const char *> &n : names) {
        n.first->setObjectName(n.second);
    }

    for (QPushButton *b : {modifyButton, folderButton, updateButton}) {
        head->addButton(b);
    }

    for (QPushButton *b : {label4, continueButton, limitsButton, againButton}) {
        head->banner->addButton(b);
        b->hide();
    }

    label1176->setTextFormat(Qt::PlainText); // the engine's message may hold markup
    head->banner->titleLabel()->setTextFormat(Qt::PlainText);
    lastRun = makeLabel(head, Theme::Small, Theme::TextSecondary);
    head->line->addWidget(lastRun);
    head->line->addStretch(1);

    logTabs = new QTabWidget(this);
    logTabs->setObjectName("logTabs");
    logTabs->hide();
    QVBoxLayout *column = new QVBoxLayout(this);
    column->setContentsMargins(0, 0, 0, 0);
    column->setSpacing(0);
    column->addWidget(head);
    column->addWidget(logTabs, 1);
    logTabs->setMinimumHeight(Theme::scaled(110));
    column->addStretch(0);

    const auto act = [this](QPushButton *button, int action) {
        connect(button, &QPushButton::clicked, this, [this, action] {
            mainWindow->mirrorAction(action, mainWindow->currentProjectDir());
        });
    };
    act(modifyButton, MirrorsPage::ModifyOptions);
    act(folderButton, MirrorsPage::OpenFolder);
    act(updateButton, MirrorsPage::Update);
    act(againButton, MirrorsPage::Update);
    act(continueButton, MirrorsPage::Continue);
    act(limitsButton, MirrorsPage::ChangeLimits);
    connect(label4, &QPushButton::clicked, this, &FinalTab::onBrowseLocalWebsite);
    connect(head->allButton, &QPushButton::clicked, this, [this] {
        mainWindow->showList();
    });
}


void FinalTab::translateTab(void)
{
    head->translate();
    modifyButton->setText(translate(_MODIFYOPT));
    folderButton->setText(translate(_UI_OPEN_FOLDER));
    updateButton->setText(translate(_UI_UPDATE));
    label4->setText(translate(_BROWSEWEBSITE));
    label4->setToolTip(translate(_BROWSE_START_TIP));
    continueButton->setText(translate(_UI_CONTINUE));
    limitsButton->setText(translate(_UI_CHANGE_LIMITS));
    againButton->setText(translate(_UI_TRY_AGAIN));
    updateLastRun();

    if (!endState) {
        return;
    }

    const MirrorEnd end = *endState;
    QString text = translate(mirrorEndTextId(end));
    text = text.left(1).toUpper() + text.mid(1); // some translations start in lower case
    QString more;

    switch (end) {
        case MirrorEnd::Complete:
            more = failedLinks == 1 ? translate(_UI_ONE_LINK_FAILED) : failedLinks > 1 ? translate(_UI_SOME_LINKS_FAILED).arg(failedLinks)
                   : translate(_UI_COPY_IN).arg(QDir::toNativeSeparators(mainWindow->currentProjectDir()));
            break;

        case MirrorEnd::Capped:
        case MirrorEnd::Stopped:
            more = text.section('\n', 1, 1);
            break;

        case MirrorEnd::RolledBack:
        case MirrorEnd::Failed:
            // Explain the engine's reason, or else quote a failed mirror's message as WinHTTrack does.
            more = mirrorReasonText(endReason);

            if (more.isEmpty() && end == MirrorEnd::Failed && !endMessage.isEmpty()) {
                more = "\"" + endMessage + "\"";
            }

            if (more.isEmpty()) {
                more = text.section('\n', 1, 1);
            }

            break;
    }

    const Banner::Tone tone = end == MirrorEnd::Complete ? Banner::Success : end == MirrorEnd::Capped || end == MirrorEnd::Stopped ? Banner::Warning : Banner::Danger;
    head->banner->show(tone, text.section('\n', 0, 0), more);
    label4->setVisible(end == MirrorEnd::Complete);
    continueButton->setVisible(end == MirrorEnd::Stopped);
    limitsButton->setVisible(end == MirrorEnd::Capped);
    againButton->setVisible(end == MirrorEnd::Failed || end == MirrorEnd::RolledBack);

    if (end == MirrorEnd::Capped) {
        head->setState("warning", translate(_UI_LIMIT_REACHED), Theme::Warning);
    } else if (end == MirrorEnd::Failed || end == MirrorEnd::RolledBack) {
        head->setState("failed", translate(_UI_FAILED), Theme::Danger);
    } else {
        head->setState(end == MirrorEnd::Complete ? MirrorInfo::Finished : MirrorInfo::Interrupted);
    }
}


void FinalTab::updateLastRun()
{
    lastRun->setText(shown.lastRun.isValid() ? translate(_UI_LAST_RUN) + ": " + lastRunText(shown.lastRun, QDateTime::currentDateTime()) : QString());
}


void FinalTab::showNumbers()
{
    const t_InpInfo &info = mainWindow->SInfo;
    head->setStat(MirrorHead::Links, translate(_UI_OF).arg(info.lien_n).arg(qMax(0, info.lien_tot - 1)));
    head->setStat(MirrorHead::Bytes, byteCountText(info.stat_bytes));
    head->setStat(MirrorHead::Written, QString::number(info.stat_written));
    head->setStat(MirrorHead::Rate, byteRateText(info.rate));
    head->setStat(MirrorHead::Time, elapsedTimeText(info.stat_time));
    head->setStat(MirrorHead::Errors, QString::number(info.stat_errors));
}


void FinalTab::showEndState(MirrorEnd end, const QString &message, const QString &reason)
{
    endState = end;
    endMessage = message;
    endReason = reason;
    failedLinks = mainWindow->engineLog.failedSummary().count;
    shown = MirrorInfo();
    shown.dir = mainWindow->currentProjectDir();
    shown.lastRun = QDateTime::currentDateTime();
    head->setMirror(mainWindow->currentProject, mainWindow->currentAddress());
    showNumbers();
    translateTab();
    logTabs->setCurrentIndex(failedLinks > 0 ? 1 : 0);
}


void FinalTab::readNumbers(const QString &dir)
{
    // Engines before 3.52 write bytes and end the time with " : ". Later ones write units, and the errors on the same line.
    static const QRegularExpression total("mirror (?:complete in|aborted after) ([^:]+?) ?:.*?(\\d+) links scanned, (\\d+) files written \\(([\\d.]+) (bytes|[KMGTP]?i?B)");
    static const QRegularExpression speed("received at ([\\d.]+) (bytes/sec|[KMGTP]?i?B/s)");
    static const QRegularExpression counts("(?:^\\(|: )(\\d+|no) errors?[,;]");

    for (int i = 0; i < MirrorHead::StatCount; i++) {
        head->setStat(MirrorHead::Stat(i), QString());
    }

    mainWindow->initSInfo();
    QFile file(dir + "/hts-log.txt");

    if (!file.open(QIODevice::ReadOnly)) {
        return;
    }

    // The totals are the last lines of the log.
    file.seek(qMax(qint64(0), file.size() - 4096));

    for (const QString &line : QString::fromUtf8(file.readAll()).remove('\r').split('\n')) {
        const QRegularExpressionMatch m = total.match(line);
        const QRegularExpressionMatch s = speed.match(line);
        const QRegularExpressionMatch c = counts.match(line);

        if (m.hasMatch()) {
            head->setStat(MirrorHead::Time, m.captured(1));
            head->setStat(MirrorHead::Links, m.captured(2));
            head->setStat(MirrorHead::Written, m.captured(3));
            head->setStat(MirrorHead::Bytes, m.captured(5) == "bytes" ? byteCountText(m.captured(4).toLongLong()) : m.captured(4) + " " + m.captured(5));
        }

        if (s.hasMatch()) {
            head->setStat(MirrorHead::Rate, s.captured(2) == "bytes/sec" ? byteRateText(s.captured(1).toLong()) : s.captured(1) + " " + s.captured(2));
        }

        if (c.hasMatch()) {
            head->setStat(MirrorHead::Errors, QString::number(c.captured(1).toInt()));
            mainWindow->SInfo.stat_errors = c.captured(1).toInt();
        }
    }
}


void FinalTab::showPast(const MirrorInfo &mirror)
{
    shown = mirror;
    endState = mirror.state == MirrorInfo::Interrupted ? MirrorEnd::Stopped : MirrorEnd::Complete;
    endMessage.clear();
    endReason.clear();
    head->setMirror(mirror.name, mirror.url);

    ProgressTab *progress = mainWindow->progressTab();
    progress->moveLogPages(progress->tabWidget, logTabs);
    progress->loadLog(mirror.dir);
    failedLinks = progress->failedSheet->rowCount();
    readNumbers(mirror.dir);
    translateTab();
    logTabs->setCurrentIndex(failedLinks > 0 ? 1 : 0);
}


void FinalTab::onBrowseLocalWebsite()
{
    mainWindow->browseMirror(mainWindow->currentProjectDir());
}
