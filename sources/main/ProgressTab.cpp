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

#include <stdio.h>
#include <stdlib.h>

#include <QProgressBar>
#include <QTableView>
#include <QPushButton>
#include <QMutexLocker>
#include <QScrollBar>
#include <QTimer>
#include <QEvent>
#include <QLabel>
#include <QObject>
#include <QPalette>
#include <QResizeEvent>
#include <QStringList>
#include <QTabWidget>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QApplication>
#include <QClipboard>
#include <QComboBox>
#include <QFile>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLineEdit>
#include <QRegularExpression>
#include <QStackedWidget>
#include <QTabBar>
#include <QVBoxLayout>

#ifndef NStatsBuffer
#define NStatsBuffer  14
#endif



#include "includes/httraqt.h"
#include "includes/ProgressTab.h"
#include "includes/LogView.h"
#include "includes/MirrorHead.h"
#include "includes/buttonPanel.h"
#include "includes/icons.h"
#include "includes/uikit.h"
#include "includes/TransferDialog.h"
#include "includes/transferrow.h"
#include "includes/progresstext.h"
#include "includes/droppedurls.h"
#include "includes/stoprequest.h"

// Last, because the engine's concat() macro breaks <filesystem>.
#ifdef __cplusplus
extern "C" {
#endif


// #include <htscore.h>
#include "httrack-library.h"
#include "htsopt.h"

#ifdef __cplusplus
}
#endif

// Returns the tab widget that holds @p page, since the end page borrows the log tabs.
static QTabWidget *tabsOf(QWidget *page)
{
    for (QWidget *w = page->parentWidget(); w != nullptr; w = w->parentWidget()) {
        if (QTabWidget *tabs = qobject_cast<QTabWidget *>(w)) {
            return tabs;
        }
    }

    return nullptr;
}


static void setPageTitle(QWidget *page, const QString &title)
{
    if (QTabWidget *tabs = tabsOf(page)) {
        tabs->setTabText(tabs->indexOf(page), title);
    }
}


// The rows of both tables look like the rows of the Mirrors page.
static QTableWidget *makeTable(QWidget *parent, const char *name, int columns)
{
    QTableWidget *t = new QTableWidget(0, columns, parent);
    t->setObjectName(name);
    t->setFrameShape(QFrame::NoFrame);
    t->setShowGrid(false);
    t->setEditTriggers(QAbstractItemView::NoEditTriggers);
    t->setSelectionMode(QAbstractItemView::NoSelection);
    t->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    t->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    t->setFocusPolicy(Qt::StrongFocus);
    t->setTabKeyNavigation(false);
    t->verticalHeader()->hide();
    t->verticalHeader()->setMinimumSectionSize(20);
    t->verticalHeader()->setDefaultSectionSize(Theme::scaled(40));
    t->horizontalHeader()->setSectionsClickable(false);
    t->horizontalHeader()->setHighlightSections(false);
    t->horizontalHeader()->setMinimumSectionSize(24);
    t->horizontalHeader()->setSectionResizeMode(QHeaderView::Fixed);
    t->horizontalHeader()->setFixedHeight(Theme::scaled(32));
    return t;
}


// A page of the tab widget: a line below the tabs, then the content.
static QVBoxLayout *pageColumn(QWidget *page)
{
    QVBoxLayout *column = new QVBoxLayout(page);
    column->setContentsMargins(0, 0, 0, 0);
    column->setSpacing(0);
    column->addWidget(new Hairline(page));
    return column;
}


ProgressTab::ProgressTab(QWidget *parent, Qt::WindowFlags fl)
    : QWidget(parent, fl)
{
    this->mainWindow = static_cast<HTTraQt*>(parent);
    this->mainWindow->global_opt = nullptr;
    setObjectName("ProgressTab");

    head = new MirrorHead(this);
    modifyButton = makeButton(head, ButtonKind::Ghost, "settings");
    pauseButton = makeButton(head, ButtonKind::Outline, "paused");
    stopPageButton = makeButton(head, ButtonKind::Outline, "stop");
    modifyButton->setObjectName("modifyButton");
    pauseButton->setObjectName("pauseButton");
    stopPageButton->setObjectName("stopPageButton");
    head->addButton(modifyButton);
    head->addButton(pauseButton);
    head->addButton(stopPageButton);
    i0 = head->statValue(MirrorHead::Bytes);
    i1 = head->statValue(MirrorHead::Time);
    i2 = head->statValue(MirrorHead::Links);
    i4 = head->statValue(MirrorHead::Rate);
    i5 = head->statValue(MirrorHead::Errors);
    i6 = head->statValue(MirrorHead::Written);
    inforun = makeLabel(head, Theme::Small, Theme::TextSecondary);
    l_actconn = makeLabel(head, Theme::Small, Theme::TextSecondary);
    i3 = makeLabel(head, Theme::Small, Theme::TextSecondary);
    l_updated = makeLabel(head, Theme::Small, Theme::TextSecondary);
    i7 = makeLabel(head, Theme::Small, Theme::TextSecondary);
    inforun->setObjectName("inforun");

    for (QLabel *l : {inforun, l_actconn, i3, l_updated, i7}) {
        head->line->addWidget(l);

        if (l == i3 || l == inforun) {
            QLabel *dot = makeLabel(head, Theme::Small, Theme::TextTertiary);
            dot->setText(QString(QChar(0x00b7)));
            head->line->addWidget(dot);
        }
    }

    head->line->addStretch(1);

    tabWidget = new QTabWidget(this);
    tabWidget->setObjectName("tabWidget");
    tabWidgetPage1 = buildTransfers();
    tabLog = buildLog();
    tabFailed = buildFailed();
    tabWidget->addTab(tabWidgetPage1, QString());
    tabWidget->addTab(tabLog, QString());
    tabWidget->addTab(tabFailed, QString());

    QVBoxLayout *column = new QVBoxLayout(this);
    column->setContentsMargins(0, 0, 0, 0);
    column->setSpacing(0);
    column->addWidget(head);
    column->addWidget(tabWidget, 1);
    // Its pages scroll, so on a small screen the numbers above keep their room.
    tabWidget->setMinimumHeight(Theme::scaled(110));

    UrlDropFilter *drop = new UrlDropFilter(this, UrlDropFilter::FilesLinksAndText, [this](const QStringList & urls) {
        // Ask after the drop returns, so the question does not block the drag source.
        QTimer::singleShot(0, this->mainWindow, [p = this->mainWindow, urls]() {
            p->addDroppedUrls(urls);
        });
    });
    drop->enabled = [this]() {
        return mirrorStoppable(this->mainWindow->global_opt, this->mainWindow->termine, this->mainWindow->soft_term_requested);
    };
    installEventFilter(drop);
    setAcceptDrops(true);
    logView->installEventFilter(this);

    connect(head->allButton, &QPushButton::clicked, this, [this] {
        mainWindow->showList();
    });
    connect(modifyButton, &QPushButton::clicked, this, [this] {
        mainWindow->modifyOptAct->trigger();
    });
    connect(pauseButton, &QPushButton::clicked, this, [this] {
        mainWindow->pauseOptAct->trigger();
    });
    connect(mainWindow->pauseOptAct, &QAction::toggled, this, [this](bool on) {
        setButtonIcon(pauseButton, on ? "play" : "paused");
        pauseButton->setText(translate(on ? _UI_RESUME : _PAUSETRANSF));
    });
    connect(stopPageButton, &QPushButton::clicked, this, [this] {
        mainWindow->buttonsWidget->onStop();
    });
}


QWidget *ProgressTab::buildTransfers()
{
    QWidget *page = new QWidget(this);
    page->setObjectName("tabWidgetPage1");
    progressSheet = makeTable(page, "progressSheet", ColumnCount);
    showSurface(progressSheet);
    progressSheet->setRowCount(NStatsBuffer);
    pageColumn(page)->addWidget(progressSheet, 1);

    for (int i = 0; i < NStatsBuffer; i++) {
        QLabel *op = makeLabel(nullptr, Theme::Body, Theme::TextSecondary);
        op->setContentsMargins(16, 0, 0, 0);
        progressSheet->setCellWidget(i, Operation, op);
        ElidedLabel *file = new ElidedLabel(nullptr, Theme::Mono);
        file->setContentsMargins(16, 0, 0, 0);
        progressSheet->setCellWidget(i, File, file);

        // The bar keeps the file's name as its text for screen readers.
        QWidget *cell = new QProgressBar();
        QProgressBar *pb = static_cast<QProgressBar *>(cell);
        pb->setRange(0, 1000);
        pb->setTextVisible(false);
        pb->setContentsMargins(16, 0, 0, 0);
        progressSheet->setCellWidget(i, Progress, pb);

        QLabel *size = makeLabel(nullptr, Theme::Body, Theme::TextSecondary);
        size->setContentsMargins(16, 0, 0, 0);
        progressSheet->setCellWidget(i, Size, size);

        QPushButton *nb = makeButton(nullptr, ButtonKind::Ghost);
        nb->setHidden(true);
        cancelButtons << nb;
        progressSheet->setCellWidget(i, Skip, nb);
        progressSheet->setRowHeight(i, Theme::scaled(40));
        progressSheet->setRowHidden(i, true);
        connect(nb, &QPushButton::pressed, this, &ProgressTab::cancelDwnload);
    }

    connect(progressSheet, &QTableWidget::cellClicked, this, &ProgressTab::showTransfer);
    return page;
}


QWidget *ProgressTab::buildLog()
{
    QWidget *page = new QWidget(this);
    page->setObjectName("tabLog");
    QVBoxLayout *column = pageColumn(page);
    QHBoxLayout *tools = new QHBoxLayout;
    tools->setContentsMargins(16, 8, 12, 8);
    tools->setSpacing(8);
    logFilter = new QComboBox(page);
    logFilter->setObjectName("logFilter");
    logFind = new QLineEdit(page);
    logFind->setObjectName("logFind");
    logFind->addAction(Icons::icon("search", Theme::TextSecondary), QLineEdit::TrailingPosition);
    logFileButton = makeButton(page, ButtonKind::Ghost, "external");
    logFileButton->setObjectName("logFileButton");
    tools->addWidget(logFilter);
    tools->addWidget(logFind, 1);
    tools->addWidget(logFileButton);
    column->addLayout(tools);
    column->addWidget(new Hairline(page));
    logStack = new QStackedWidget(page);
    logView = new LogView(logStack);
    logView->setObjectName("logView");
    showSurface(logView);
    logView->setMaximumBlockCount(EngineLog::capacity);
    logStack->addWidget(logView);
    logStack->addWidget(new EmptyState(logStack));
    logStack->setCurrentIndex(1);
    column->addWidget(logStack, 1);

    connect(logFilter, &QComboBox::currentIndexChanged, this, [this](int hide) {
        logView->setHidden(qMax(0, hide)); // the combo order is the hide bits
    });
    connect(logFind, &QLineEdit::returnPressed, this, [this] {
        setFieldError(logFind, !logView->findNext(logFind->text()) && !logFind->text().isEmpty());
    });
    connect(logFind, &QLineEdit::textEdited, this, [this] {
        setFieldError(logFind, false);
    });
    connect(logFileButton, &QPushButton::clicked, this, [this] {
        if (mainWindow->SInfo.stat_errors > 0) {
            mainWindow->viewErrorLog();
        } else {
            mainWindow->viewLog();
        }
    });
    return page;
}


QWidget *ProgressTab::buildFailed()
{
    QWidget *page = new QWidget(this);
    page->setObjectName("tabFailed");
    failedSheet = makeTable(page, "failedSheet", 3);
    showSurface(failedSheet);
    failedSheet->setIconSize(QSize(16, 16));
    failedSheet->setHorizontalScrollMode(QAbstractItemView::ScrollPerPixel);
    failedStack = new QStackedWidget(page);
    failedStack->addWidget(failedSheet);
    failedStack->addWidget(new EmptyState(failedStack));
    failedStack->setCurrentIndex(1);
    pageColumn(page)->addWidget(failedStack, 1);
    connect(failedSheet, &QTableWidget::cellClicked, this, [this](int row, int column) {
        if (column == 2) {
            QApplication::clipboard()->setText(failedSheet->item(row, 0)->text());
        }
    });
    return page;
}


void ProgressTab::resizeEvent(QResizeEvent *)
{
    sizeColumns();
}


void ProgressTab::sizeColumns()
{
    using Theme::scaled;
    const int room = width();
    int op = scaled(84);
    int skip = 0;

    for (const QPushButton *b : std::as_const(cancelButtons)) {
        skip = qMax(skip, b->sizeHint().width());
    }

    skip += 13; // the gap at the right edge
    const int size = scaled(88);
    const int bar = room > scaled(640) ? scaled(176) : scaled(96);
    progressSheet->setColumnWidth(Operation, op);
    progressSheet->setColumnWidth(File, qMax(80, room - op - bar - size - skip));
    progressSheet->setColumnWidth(Progress, bar);
    progressSheet->setColumnWidth(Size, size);
    progressSheet->setColumnWidth(Skip, skip);

    const int copy = scaled(44);
    const int all = tabsOf(tabFailed) != nullptr ? tabsOf(tabFailed)->width() : room;
    const int reason = qMin(scaled(300), all / 3);
    failedSheet->setColumnWidth(0, qMax(80, all - reason - copy));
    failedSheet->setColumnWidth(1, reason);
    failedSheet->setColumnWidth(2, copy);
}


void ProgressTab::translateTab()
{
    head->translate();
    head->setMirror(mainWindow->currentProject, QString());
    modifyButton->setText(translate(_MODIFYOPT));
    pauseButton->setText(translate(mainWindow->pauseOptAct->isChecked() ? _UI_RESUME : _PAUSETRANSF));
    stopPageButton->setText(translate(_UI_STOP));
    l_actconn->setText(translate(_CONNECTIONS));
    l_updated->setText(translate(_FILESUP));
    static_cast<EmptyState *>(logStack->widget(1))->setContent("finished", translate(_LOG_EMPTY), QString());
    static_cast<EmptyState *>(failedStack->widget(1))->setContent("finished", translate(_UI_NO_FAILED), QString());
    logView->setAccessibleName(translate(_LOG));

    const int filter = qMax(0, logFilter->currentIndex());
    logFilter->clear();
    logFilter->addItems(translatedList(_LOG_FILTER_LIST));
    logFilter->setCurrentIndex(filter);
    logFilter->setAccessibleName(translate(_UI_FILTER));
    logFind->setPlaceholderText(translate(_FIND_TIP));
    logFind->setAccessibleName(translate(_FIND_TIP));
    logFileButton->setText(translate(_UI_LOG_FILE));

    tabWidget->setTabText(tabWidget->indexOf(tabWidgetPage1), translate(_PROGR));
    setPageTitle(tabLog, translate(_LOG));
    setPageTitle(tabFailed, translate(_FAILED_LINKS));
    failedSheet->setHorizontalHeaderLabels({translate(_URL), translate(_REASON), QString()});

    for (int i = 0; i < cancelButtons.count(); i++) {
        const QString skip = translate(_SKIP); // the translations write it in capitals
        cancelButtons[i]->setText(skip.left(1) + skip.mid(1).toLower());
        cancelButtons[i]->setToolTip(translate(i == 0 ? _SKIP_PARSE_TIP : _SKIP_TIP)); // row 0 also stops a parse
    }

    sizeColumns(); // a longer translation of SKIP needs a wider column

    progressSheet->setHorizontalHeaderLabels({translate(_OP), translate(_FILE), translate(_PROGR), translate(_SIZE), QString()});
    showState();
}


void ProgressTab::setRowName(int row, const QString &text, const QString &tip)
{
    ElidedLabel *name = static_cast<ElidedLabel *>(progressSheet->cellWidget(row, File));
    QProgressBar *bar = static_cast<QProgressBar *>(progressSheet->cellWidget(row, Progress));

    if (name->text() != text) {
        name->setText(text);
        bar->setFormat(text);
        bar->setAccessibleName(text);
    }

    if (name->toolTip() != tip) {
        name->setToolTip(tip);
        bar->setToolTip(tip);
    }
}


void ProgressTab::showState()
{
    if (mainWindow->global_opt == nullptr) {
        return;
    }

    if (mainWindow->SInfo.stat_nsocket == -1) {
        head->setState(MirrorInfo::Scheduled);
    } else if (mainWindow->soft_term_requested) {
        head->setState("stop", translate(_UI_STOPPING), Theme::Warning);
    } else {
        head->setState(mainWindow->pauseHeld ? MirrorInfo::Paused : MirrorInfo::Running);
    }
}


void ProgressTab::showTransfer(int row, int column)
{
    if (column == Skip) {
        return;
    }

    HTTraQt *const main = mainWindow;
    auto activeRows = [main]() {
        QVector<t_StatsBuffer> rows;
        QMutexLocker lock(&main->mutex);

        for (const t_StatsBuffer &r : main->StatsBuffer) {
            if (!r.strStatus.isEmpty()) {
                rows << r;
            }
        }

        return rows;
    };

    bool active;
    QString key;
    {
        QMutexLocker lock(&mainWindow->mutex);
        active = !mainWindow->StatsBuffer[row].strStatus.isEmpty();
        key = transferKey(mainWindow->StatsBuffer[row]);
    }

    if (!active) {
        return;
    }

    TransferDialog *dialog = new TransferDialog(activeRows, key, this);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    dialog->show();
}


void ProgressTab::cancelDwnload()
{
    if (mainWindow->global_opt == nullptr) {
        return;
    }

    QObject *p;
    p = sender();

    for(int i = 0; i < cancelButtons.count(); ++i) {
        if (p == cancelButtons[i]) {
            if (skipParse(mainWindow->global_opt, i, scanningShown)) {
                break;
            }

            // A refused cancel needs no action.
            hts_boolean queued = hts_cancel_transfer(mainWindow->global_opt, mainWindow->StatsBuffer[i].slot,
                                                     mainWindow->StatsBuffer[i].id);
            Q_UNUSED(queued);
            break;
        }
    }
}


bool ProgressTab::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == logView && event->type() == QEvent::Show) {
        // Showing a log that got text while hidden scrolls it to the end of the longest line.
        QTimer::singleShot(0, logView, [this]() {
            logView->horizontalScrollBar()->setValue(0);
        });
    }

    return QWidget::eventFilter(watched, event);
}

void ProgressTab::showLog()
{
    const EngineLog::Batch batch = mainWindow->engineLog.take();

    if (batch.lines.isEmpty() && batch.failed.isEmpty()) {
        return;
    }

    for (const EngineLog::Line &line : batch.lines) {
        logView->appendPlainText(EngineLog::format(line));
    }

    for (const EngineLog::FailedLink &link : batch.failed) {
        addFailed(link.url, link.reason);
    }

    updateFailedCount();
    updateEmptyLog();
}


void ProgressTab::addFailed(const QString &url, const QString &reason)
{
    if (failedSheet->rowCount() >= EngineLog::capacity) {
        failedSheet->removeRow(0);
    }

    const int row = failedSheet->rowCount();
    failedSheet->insertRow(row);
    QTableWidgetItem *address = new QTableWidgetItem(Icons::icon("failed", Theme::Danger), url);
    address->setFont(Theme::font(Theme::Mono));
    address->setToolTip(url);
    QTableWidgetItem *why = new QTableWidgetItem(reason);
    why->setForeground(Theme::color(Theme::Danger));
    why->setToolTip(reason);
    QTableWidgetItem *copy = new QTableWidgetItem(Icons::icon("copy", Theme::TextSecondary), QString());
    copy->setToolTip(translate(_UI_COPY_ADDRESS));
    failedSheet->setItem(row, 0, address);
    failedSheet->setItem(row, 1, why);
    failedSheet->setItem(row, 2, copy);
}


void ProgressTab::updateFailedCount()
{
    failedStack->setCurrentIndex(failedSheet->rowCount() > 0 ? 0 : 1);

    if (QTabWidget *tabs = tabsOf(tabFailed)) {
        tabs->tabBar()->setTabData(tabs->indexOf(tabFailed), failedSheet->rowCount());
        tabs->setTabText(tabs->indexOf(tabFailed), tabs->tabText(tabs->indexOf(tabFailed))); // measures the tab again
        tabs->tabBar()->updateGeometry();
        tabs->tabBar()->update();
    }
}


void ProgressTab::updateEmptyLog()
{
    logStack->setCurrentIndex(logView->document()->isEmpty() ? 1 : 0);
}


void ProgressTab::loadLog(const QString &dir)
{
    clearLog();
    QFile file(dir + "/hts-log.txt");

    if (!file.open(QIODevice::ReadOnly)) {
        return;
    }

    const qint64 most = 4 << 20;

    if (file.size() > most) {
        file.seek(file.size() - most);
        file.readLine();
    }

    static const QRegularExpression failed("^[^\\t]*\\t?Error:\\s+\"(.*)\" \\((-?\\d+)\\) (?:after \\d+ retries )?at link (\\S+)");
    QStringList lines;

    for (const QString &line : QString::fromUtf8(file.readAll()).remove('\r').split('\n')) {
        if (line.isEmpty()) {
            continue;
        }

        lines << line;
        const QRegularExpressionMatch m = failed.match(line);

        if (m.hasMatch()) {
            const QString code = m.captured(2).toInt() > 0 ? " (" + m.captured(2) + ")" : QString();
            addFailed(m.captured(3), m.captured(1) + code);
        }
    }

    logView->setPlainText(lines.mid(qMax(qsizetype(0), lines.size() - EngineLog::capacity)).join('\n'));
    updateFailedCount();
    updateEmptyLog();
}


void ProgressTab::clearLog()
{
    logView->clear();
    failedSheet->setRowCount(0);
    updateFailedCount();
    updateEmptyLog();
}


void ProgressTab::moveLogPages(QTabWidget *from, QTabWidget *to)
{
    for (QWidget *page : {static_cast<QWidget *>(tabLog), static_cast<QWidget *>(tabFailed)}) {
        const int i = from->indexOf(page);

        if (i >= 0) {
            const QString title = from->tabText(i);
            from->removeTab(i);
            to->addTab(page, title);
        }
    }

    to->setVisible(to->count() > 0);
    updateFailedCount();
}


void ProgressTab::setTrayToolTip(const QString &text)
{
    // The page refreshes ten times a second, and the tooltip rarely changes.
    if (mainWindow->trayIcon->toolTip() != text) {
        mainWindow->trayIcon->setToolTip(text);
    }
}


// Refresh
void ProgressTab::update()
{
    showLog();

    if (mainWindow->global_opt == nullptr) {
        return;
    }

    QMutexLocker lock(&mainWindow->mutex);

    pollEngine();

    if (!mainWindow->termine) {
        if (mainWindow->SInfo.refresh) {
            hts_is_parsing(mainWindow->global_opt, 0);        // refresh while parsing

            // while(INFILLMEM_LOCKED) Sleep(10);    // attendre au cas où
            if (!mainWindow->termine) {
                inProcessRefresh();    // on refresh!
            }
        }
    }
}


void ProgressTab::inProcessRefresh()
{
    if (mainWindow->termine) {
        return;
    }

    if (!mainWindow->SInfo.refresh) {
        return;
    }

    QString lnk;

    head->setMirror(mainWindow->currentProject, mainWindow->currentAddress());
    showState();

    if (mainWindow->SInfo.stat_back) {
        lnk = QString::asprintf("%d/%d (+%d)", mainWindow->SInfo.lien_n, mainWindow->SInfo.lien_tot - 1, mainWindow->SInfo.stat_back);
    } else {
        lnk = QString::asprintf("%d/%d", mainWindow->SInfo.lien_n, mainWindow->SInfo.lien_tot - 1);
    }


    // trayIcon stays null when the desktop has no system tray.
    bool isIconic = mainWindow->trayIcon != nullptr && mainWindow->trayIcon->isVisible();

    // not Iconmodus
    if (isIconic == false) {
        const int parsePercent = updateStatusLine();
        updateCounters(lnk);
        updateTransferRows(parsePercent);
    }

    updateTitle(lnk, isIconic);
}


int ProgressTab::updateStatusLine()
{
    const bool stopping = mainWindow->soft_term_requested;
    const bool paused = !stopping && hts_setpause(mainWindow->global_opt, -1);
    const int parsePercent = stopping || paused ? 0 : hts_is_parsing(mainWindow->global_opt, -1);
    const bool parsing = parsePercent != 0;
    const int phase = parsing ? hts_is_testing(mainWindow->global_opt) : 0;
    const QString text = paused ? translate(_UI_PAUSED_HELP) : statusText(stopping, false, false, parsing, phase, inforun->text());

    if (inforun->text() != text) {
        inforun->setText(text);
    }

    return parsePercent;
}


void ProgressTab::updateCounters(const QString &lnk)
{
    Q_UNUSED(lnk);
    const t_InpInfo &info = mainWindow->SInfo;
    head->setStat(MirrorHead::Time, elapsedTimeText(info.stat_time));
    head->setStat(MirrorHead::Bytes, byteCountText(info.stat_bytes));
    head->setStat(MirrorHead::Links, translate(_UI_OF).arg(info.lien_n).arg(qMax(0, info.lien_tot - 1)),
                  info.stat_back > 0 ? translate(_UI_WAITING).arg(info.stat_back) : QString());
    i3->setText(QString::number(qMax(0, info.stat_nsocket)));
    head->setStat(MirrorHead::Rate, byteRateText(info.irate), translate(_UI_AVERAGE).arg(byteRateText(info.rate)));
    head->setStat(MirrorHead::Errors, QString::number(info.stat_errors));
    head->setStat(MirrorHead::Written, QString::number(info.stat_written));

    QString tempo;
    int pc = 0;

    if (mainWindow->SInfo.stat_written) {
        pc = static_cast<int>((mainWindow->SInfo.stat_updated * 100) / (mainWindow->SInfo.stat_written));
    }


    if (pc) {
        tempo = QString::asprintf("%d (%d%%)", mainWindow->SInfo.stat_updated, pc);
    } else {
        tempo = QString::asprintf("%d", mainWindow->SInfo.stat_updated);
    }

    i7->setText(tempo);
}


void ProgressTab::updateTransferRows(int parsePercent)
{
    const bool parsing = parsePercent != 0;
    {
        {
            for(int i = 0; i < NStatsBuffer; i++) {
                if (mainWindow->StatsBuffer[i].sizeTotal > 0) {
                    TStamp d = (static_cast<TStamp>(mainWindow->StatsBuffer[i].size) * 1000);
                    d = d / (static_cast<TStamp>(mainWindow->StatsBuffer[i].sizeTotal));
                    mainWindow->StatsBuffer[i].offset = static_cast<int>(d);

                    QLabel *tsize = static_cast<QLabel *>(progressSheet->cellWidget(i, Size));
                    tsize->setText(byteCountText(mainWindow->StatsBuffer[i].sizeTotal));
                } else {
                    static_cast<QLabel *>(progressSheet->cellWidget(i, Size))->setText("?");
                    mainWindow->StatsBuffer[i].offset = 0;
                }
            }
        }

        if (!parsing) {
            QProgressBar *p;
            p = static_cast<QProgressBar *>(progressSheet->cellWidget(0, Progress));
            p->setRange(0, 1000);

            p = static_cast<QProgressBar *>(progressSheet->cellWidget(0, Progress));
            p->setValue(mainWindow->StatsBuffer[0].offset);
        }

        for (int j = 1; j < NStatsBuffer; j++) {
            QProgressBar *p;
            p = static_cast<QProgressBar *>(progressSheet->cellWidget(j, Progress));
            p->setRange(0, 1000);

            p = static_cast<QProgressBar *>(progressSheet->cellWidget(j, Progress));
            p->setValue(mainWindow->StatsBuffer[j].offset);
        }

        scanningShown = parsing != 0;

        // redraw en boucle
        {
            int i = 0;

            if (parsing) {
                i++;
            }

            for( ; i < NStatsBuffer; i++) {
                QString st;
                QLabel *ti = static_cast<QLabel *>(progressSheet->cellWidget(i, Operation));
                st = mainWindow->StatsBuffer[i].strStatus;
                st.replace("&", "&&");

                if (st.length() == 0) {
                    progressSheet->cellWidget(i, Skip)->setHidden(true);

                    if (progressSheet->isRowHidden(i) == false) {
                        progressSheet->setRowHidden(i, true);
                    }
                } else {
                    progressSheet->cellWidget(i, Skip)->setHidden(false);

                    if (progressSheet->isRowHidden(i) == true) {
                        progressSheet->setRowHidden(i, false);
                    }

                    ti->setText(st);

                    setRowName(i, mainWindow->StatsBuffer[i].name, mainWindow->StatsBuffer[i].file);

                    if ((mainWindow->StatsBuffer[i].strStatus.length() == 0) != (mainWindow->StatsBuffer[i].actived)) {
                        mainWindow->StatsBuffer[i].actived = !mainWindow->StatsBuffer[i].actived;

                        if (!mainWindow->StatsBuffer[i].actived) {
                            progressSheet->cellWidget(i, Skip)->setHidden(true);
                        } else {
                            progressSheet->cellWidget(i, Skip)->setHidden(false);
                        }
                    }

                    /*      } else {

                              progressSheet->cellWidget(i, Skip)->setHidden(true);
                          }*/
                }
            }
        }
        //
    }

    /* else*/
    if (parsing) {  // parsing
        //
        QProgressBar *p;
        p = static_cast<QProgressBar *>(progressSheet->cellWidget(0, Progress));
        p->setRange(0, 100);
        p->setValue(parsePercent);

        QLabel *ti = static_cast<QLabel *>(progressSheet->cellWidget(0, Operation));
        ti->setText(translate(_SCANNING));

        setRowName(0, mainWindow->StatsBuffer[0].name, mainWindow->StatsBuffer[0].file);
        progressSheet->setRowHidden(0, false);

    }
}


void ProgressTab::updateTitle(const QString &lnk, bool isIconic)
{
    QString info;

    if (mainWindow->SInfo.stat_nsocket == -1) {
        QProgressBar *bar = static_cast<QProgressBar *>(progressSheet->cellWidget(0, Progress));
        setRowName(0, translate(_WAITSPECHOUR));
        bar->setRange(0, qMax(mainWindow->SInfo.ft, 1));
        bar->setValue(qBound(0, mainWindow->SInfo.ft - mainWindow->SInfo.stat_time, bar->maximum()));
        progressSheet->setRowHidden(0, false);

        if (isIconic == true /*&& ( !this_CSplitterFrame->iconifie )*/) {    // minimized, but not to the tray
            info = QString::asprintf("[%d s]", mainWindow->SInfo.stat_time);
            setTrayToolTip(info);
        } else {
            info =  translate(_MIRRWAIT);
            info.replace("%d", QString::number(mainWindow->SInfo.stat_time));
        }

    } else {
        if (isIconic == true ) {    // iconmodus
            info = QString("[" +  lnk + "]");
            setTrayToolTip(info);
        } else {
            info = translate(_MIRRINPROGRESS);
            info.replace("%s,", QString(lnk + ","));
            info.replace("%s", byteCountText(mainWindow->SInfo.stat_bytes));
        }
    }

    if (!info.isEmpty()) {
        mainWindow->showTitle(info);
    }
}



