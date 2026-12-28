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

#include <utility>
#include <QSystemTrayIcon>
#include <QApplication>
#include <QMutexLocker>
#include <QMenu>
#include <QDir>
#include <QFileDialog>
#include <QIcon>
#include <QStackedWidget>
#include <QTableWidget>
// #include <QSound>


#include <QSessionManager>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QGridLayout>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QStyle>
#include <QAction>
#include <QActionGroup>
#include <QByteArray>
#include <QChar>
#include <QCoreApplication>
#include <QDragEnterEvent>
#include <QDragLeaveEvent>
#include <QDragMoveEvent>
#include <QDropEvent>
#include <QEvent>
#include <QFile>
#include <QFileInfo>
#include <QGuiApplication>
#include <QIODevice>
#include <QKeySequence>
#include <QLocale>
#include <QMetaObject>
#include <QMouseEvent>
#include <QPair>
#include <QPoint>
#include <QProcess>
#include <QScrollArea>
#include <QScrollBar>
#include <QSettings>
#include <QSize>
#include <QMimeData>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <exception>
#include <memory>
#include <assert.h>

//
// #include "htinterface.h"
// #include "htsstrings.h"

#include "includes/cookiesjar.h"
#include "includes/translator.h"

#include "includes/httraqt.h"
#include "includes/loginbackend.h"
#include "includes/options.h"
#include "includes/scanrules.h"
#include "version.h"
#include "includes/attention.h"
#include "includes/wini.h"
#include "includes/usersettings.h"

#include "ui_mainForm.h"

#include "includes/buttonPanel.h"
#include "../options/includes/OptionsDialog.h"
#include "includes/AboutDialog.h"
#include "includes/NewProjTab.h"
#include "includes/OptionsTab.h"
#include "includes/MirrorsPage.h"
#include "includes/Sidebar.h"
#include "includes/uikit.h"
#include "includes/ConfirmTab.h"
#include "includes/ProgressTab.h"
#include "includes/TransferDialog.h"
#include "includes/FinalTab.h"
#include "includes/stoprequest.h"
#include "includes/addurls.h"
#include "includes/mirrorend.h"
#include "includes/progresstext.h"
#include "includes/keepawake.h"
#include "includes/resourcedirs.h"
#include "includes/LogDialog.h"
#include "includes/mnemonic.h"
#include "includes/projectfiles.h"
#include "includes/engineinfo.h"
#include "includes/LinkDialog.h"
#include "includes/fitscreen.h"
#include "includes/qtcatalog.h"


class OptionsDialog;

class ProgressTab;


HTTraQt* mainWidget;

using namespace std;


void HTTraQt::launch()
{
    // A mirror that ended on its own may have left Pause ticked.
    pauseOptAct->setChecked(false);
    pauseHeld = false;
    writeLoginBundles();
    updateBundleDir();
    reloginQueue.open();
    reloginOn = loginHost->hasBackend() && !bundleDir.isEmpty() && hts_has_feature("challenge-hook") && hts_has_feature("live-login")
                && hts_has_feature("bundle-login") && hts_has_feature("challenge-target");
    m_todo = optionsTab()->comboAction->currentIndex();

    prepareCookiesJar();
    engineArgs = engineArguments(m_todo);
    liveApplied = liveOptionArgs();

    initSInfo();

    // -#u makes the engine wait until this time of day before it starts.
    const QString schedule = confirmTab()->scheduleArgument();

    if (!schedule.isEmpty()) {
        engineArgs << schedule;
    }

    termine = false;
    soft_term_requested = false;
    termine_requested = false;

    // Only the GUI thread creates and frees global_opt, so its timers never see a freed one.
    hts_init();
    global_opt = hts_create_opt();

    ProgressTab *progress = progressTab();
    progress->moveLogPages(finalTab()->logTabs, progress->tabWidget);
    progress->clearLog();
    engineLog.resetFailedSummary();
    installEngineLogHooks(global_opt, &engineLog);

    timerProgressUpdate->start(100); // WinHTTrack's refresh rate

    timerDirRefresh->start(10000); // ones per 10 seconds


    mth = QThread::create(httraq_main);

    connect(mth, &QThread::finished, this, &HTTraQt::threadFinished);

    keepAwakeStart();
    mth->start();
}


// Enables @p menu's title when at least one of its items is enabled.
static void enableByItems(QMenu *menu)
{
    bool any = false;

    for (const QAction *act : menu->actions()) {
        any = any || (!act->isSeparator() && act->isEnabled());
    }

    menu->setEnabled(any);
}


MirrorsPage *HTTraQt::mirrorsPage() const
{
    Q_ASSERT(qobject_cast<MirrorsPage *>(widgets[ListPage]));
    return static_cast<MirrorsPage *>(widgets[ListPage]);
}

NewProjTab *HTTraQt::newProjTab() const
{
    Q_ASSERT(qobject_cast<NewProjTab *>(widgets[NewProjPage]));
    return static_cast<NewProjTab *>(widgets[NewProjPage]);
}

OptionsTab *HTTraQt::optionsTab() const
{
    Q_ASSERT(qobject_cast<OptionsTab *>(widgets[OptionsPage]));
    return static_cast<OptionsTab *>(widgets[OptionsPage]);
}

ConfirmTab *HTTraQt::confirmTab() const
{
    Q_ASSERT(qobject_cast<ConfirmTab *>(widgets[ConfirmPage]));
    return static_cast<ConfirmTab *>(widgets[ConfirmPage]);
}

ProgressTab *HTTraQt::progressTab() const
{
    Q_ASSERT(qobject_cast<ProgressTab *>(widgets[ProgressPage]));
    return static_cast<ProgressTab *>(widgets[ProgressPage]);
}

FinalTab *HTTraQt::finalTab() const
{
    Q_ASSERT(qobject_cast<FinalTab *>(widgets[FinalPage]));
    return static_cast<FinalTab *>(widgets[FinalPage]);
}

void HTTraQt::buildWindow()
{
    QVBoxLayout *window = new QVBoxLayout(centralwidget);
    window->setContentsMargins(0, 0, 0, 0);
    Card *back = new Card(centralwidget, 0, Theme::Canvas, Theme::Canvas);
    window->addWidget(back);
    QGridLayout *all = new QGridLayout(back);
    all->setContentsMargins(0, 0, 8, 8);
    all->setSpacing(0);
    sidebar = new Sidebar(back);
    all->addWidget(sidebar, 0, 0);
    // The content sits on a sheet with round corners, and a small window still shows a usable part of it.
    Card *sheet = new Card(back, 12, Theme::Surface, Theme::Line);
    all->addWidget(sheet, 0, 1);
    all->setColumnStretch(1, 1);
    all->setColumnMinimumWidth(1, 540);
    all->setRowMinimumHeight(0, 420);
    QVBoxLayout *inside = new QVBoxLayout(sheet);
    inside->setContentsMargins(1, 1, 1, 6);
    pageStack = new QStackedWidget(sheet);
    inside->addWidget(pageStack);

    widgets[ListPage] = new MirrorsPage(this);
    // The three parts of the form: the project, the addresses with the options, and the start time. The second holds the others.
    widgets[NewProjPage] = new NewProjTab(this);
    widgets[ConfirmPage] = new ConfirmTab(this);
    widgets[OptionsPage] = new OptionsTab(this);
    buttonsWidget = new buttonPanel(this);
    widgets[ProgressPage] = new ProgressTab(this);
    widgets[FinalPage] = new FinalTab(this);

    for (int page : {ListPage, ProgressPage, FinalPage}) {
        pageStack->addWidget(widgets[page]);
    }

    // The menu bar stays free, because its Preferences menu loads and saves the options of the form.
    formOverlay = new Overlay(centralwidget, 680);
    formOverlay->setObjectName("formOverlay");
    QHBoxLayout *head = new QHBoxLayout;
    head->setContentsMargins(24, 20, 20, 12);
    formTitle = makeLabel(formOverlay->cardWidget(), Theme::Heading);
    formClose = makeButton(formOverlay->cardWidget(), ButtonKind::IconOnly, "close");
    formClose->setObjectName("formClose");
    head->addWidget(formTitle, 1);
    head->addWidget(formClose);
    formOverlay->column()->addLayout(head);
    pagesScroll = new QScrollArea(formOverlay->cardWidget());
    pagesScroll->setObjectName("formScroll");
    pagesScroll->setFrameShape(QFrame::NoFrame);
    pagesScroll->setWidgetResizable(true);
    pagesScroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    pagesScroll->setFocusPolicy(Qt::NoFocus);
    pagesScroll->setWidget(optionsTab());
    optionsTab()->setAutoFillBackground(false);
    pagesScroll->viewport()->setAutoFillBackground(false);
    formOverlay->column()->addWidget(pagesScroll, 1);
    formOverlay->column()->addWidget(buttonsWidget);
    formOverlay->setScroll(pagesScroll);

    connect(formClose, &QPushButton::clicked, buttonsWidget, &buttonPanel::onStop);
    connect(formOverlay, &Overlay::escapePressed, buttonsWidget, &buttonPanel::onStop);
    connect(newProjTab(), &NewProjTab::projectEdited, this, &HTTraQt::unsettleProject);
    connect(newProjTab(), &NewProjTab::savedProjectNamed, this, [this] {
        if (currentTab == NewProjPage) {
            settleProject();
        }
    });
    connect(optionsTab(), &OptionsTab::edited, buttonsWidget, &buttonPanel::updateFooter);
    connect(confirmTab(), &ConfirmTab::scheduleChanged, buttonsWidget, &buttonPanel::updateFooter);

    MirrorsPage *list = mirrorsPage();
    connect(list, &MirrorsPage::newRequested, this, &HTTraQt::newProject);
    connect(list, &MirrorsPage::openRequested, this, &HTTraQt::openProject);
    connect(list, &MirrorsPage::retryRequested, this, &HTTraQt::refreshMirrors);
    connect(list, &MirrorsPage::pathRequested, this, &HTTraQt::chooseBaseFolder);
    connect(list, &MirrorsPage::actionRequested, this, &HTTraQt::mirrorAction);
    connect(list, &MirrorsPage::filterChanged, this, &HTTraQt::updateSidebar);
    connect(sidebar, &Sidebar::filterRequested, this, [this](const MirrorFilter & filter) {
        // "Running" leads to the page of the mirror that runs, and from there back to the list.
        if (filter.kind == MirrorFilter::Running && showsList()) {
            showRunning();
            return;
        }

        showList();
        mirrorsPage()->setFilter(filter);
        updateSidebar();
    });
    connect(sidebar, &Sidebar::searchRequested, this, [this] {
        showList();
        mirrorsPage()->startSearch();
    });
    connect(sidebar, &Sidebar::preferencesRequested, this, &HTTraQt::showPreferences);
    connect(sidebar, &Sidebar::helpRequested, this, &HTTraQt::contens);
    connect(pauseOptAct, &QAction::toggled, this, [this] {
        if (currentTab == ProgressPage) {
            refreshMirrors();
        }
    });
}


HTTraQt::HTTraQt(QWidget* parent, Qt::WindowFlags flags)
    : QMainWindow(parent, flags), reloginQueue([this](bool paused) {
    if (global_opt != nullptr) {
        hts_setpause(global_opt, paused ? 1 : 0);
    }
}), loginHost(new BrowserLoginHost(this))
{
    Theme::install();
    setupUi(this);
    setAcceptDrops(true); // Qt 6.4's QMainWindow refuses drops by default

    mainWidget = this;

    currentAppDir = qApp->applicationDirPath();

    currentLang = "English";


    mth = nullptr;

    readGUISettings();

    // QIcon picks the @2x file on a HiDPI screen, QPixmap does not.

    // The 16 to 24 px files are hinted by hand, so each size gets its own file.
    QIcon icon;

    for (int size : {16, 20, 24, 32, 48, 64, 128, 256}) {
        icon.addFile(QString(":/icons/httrack-%1.png").arg(size), QSize(size, size));
    }

    setWindowIcon(icon);

    if (!helpUrl(helpDirs, helpContentsPage).isLocalFile()) {
        qWarning("httraqt: no local help pages found");
    }

    if (readLangDir() == false) {
        qWarning("httraqt: no language catalog found, using the built-in English");
    }

    currentTab = 0;

    buildWindow();

    timerProgressUpdate = new QTimer(this);
    timerDirRefresh =  new QTimer(this);

    connect(timerProgressUpdate, &QTimer::timeout, progressTab(), &ProgressTab::update);
    connect(timerDirRefresh, &QTimer::timeout, this, &HTTraQt::refreshMirrors);

    // A log-off or shutdown stops the mirror, so that the engine marks it as interrupted.
    connect(qApp, &QGuiApplication::commitDataRequest, this, &HTTraQt::sessionEnding);

    termine = false;
    soft_term_requested = false;

    // The default Accept-Language follows the UI language, so pick it before loading the options.
    const bool langLoaded = getLangTable();

    initOptions();

    readSettings(true); // global settings

    createActions();

    // WinHTTrack greys the Mirror and Log titles while none of their items can be used.
    for (QMenu *menu : {menuMirror, menuLog}) {
        for (QAction *act : menu->actions()) {
            connect(act, &QAction::changed, menu, [menu] {
                enableByItems(menu);
            });
        }

        enableByItems(menu);
    }

    createTrayIcon();

    // Without catalogs the built-in English is expected, so only a failed catalog load is an error.
    if (!langLoaded && !catalogs.isEmpty()) {
        MessageBox::exec(this, translate(_ERR),
                         "Can't open language file!\nDefault GUI language is english", QMessageBox::Critical);

        currentLang = "English";
        selectedLang = "en";
    }

    for (QVector<QAction*>::iterator itL = actLangSelect.begin(); itL != actLangSelect.end(); ++itL) {
        if ((*itL)->data().toString() == currentLang) {
            (*itL)->setChecked(true);
            break;
        }
    }

    setLangGUI();

    activatePage(0);
}


void HTTraQt::clearStatsBuffer(void)
{
    // SInfo.refresh
    for (int i = 0; i < NStatsBuffer; i++) {
        StatsBuffer[i].strStatus = ""; // etat
        StatsBuffer[i].name = "";  // nom
        StatsBuffer[i].file = "";  // fichier
        StatsBuffer[i].slot = -1;
        StatsBuffer[i].id = 0;
        StatsBuffer[i].size = 0;
        StatsBuffer[i].sizeTotal = 0;
        StatsBuffer[i].details = "";
    }
}


void HTTraQt::threadFinished(void)
{
    const MirrorEnd end = readMirrorEnd(global_opt);
    const QString message = readMirrorError(global_opt);
    const QString reason = readMirrorReason(global_opt);
    keepAwakeStop();
    abortRelogin();

    // Cancel the options dialog like WinHTTrack does, because its OK can no longer reach the mirror.
    if (optionsWindow && optionsWindow->isVisible()) {
        optionsWindow->reject();
    }

    // WinHTTrack closes the transfer details when the mirror ends.
    for (TransferDialog *transfer : findChildren<TransferDialog *>()) {
        transfer->close();
    }

    // The last poll can be one tick old, and the end page needs the final error count.
    {
        QMutexLocker lock(&mutex);
        pollEngine();
    }

    if (global_opt != nullptr) {
        hts_free_opt(global_opt);
        global_opt = nullptr;
    }

    // As in WinHTTrack, the title says how the mirror ended.
    showEndTitle(end);

    // The final page keeps the log in view once the mirror is over.
    ProgressTab *progress = progressTab();
    progress->showLog();
    progress->moveLogPages(progress->tabWidget, finalTab()->logTabs);

    finalTab()->showEndState(end, message, reason);

    // WinHTTrack brings a window hidden in the tray back, but leaves a minimized one alone.
    if (isHidden()) {
        restoreWindow();
    }

    notifyMirrorEnd();
    activatePage(FinalPage);
    onEndMirror();

    timerProgressUpdate->stop();
    timerDirRefresh->stop();

    /* Aborted mirror or finished? */
    // The lock makes the next run preselect "Continue interrupted download", so losing it is only a warning.
    if (!markInterrupted(currentProjectDir(), mirrorEndResumable(end))) {
        qWarning() << "cannot write the interrupted.lock of" << currentProjectDir();
    }

    if (mth != nullptr) {
        mth->wait(); // finished() is sent before the thread is done with its own data
    }

    delete mth;
    mth = nullptr;

    if (quitConfirmed) {
        qApp->quit();
    }
}



void HTTraQt::switchPane()
{
    if (formOverlay->isVisible()) { // the form keeps the focus until it closes
        return;
    }

    QWidget *focused = focusWidget();

    if (focused == nullptr || !sidebar->isAncestorOf(focused)) {
        sidebar->focusCurrent();
        return;
    }

    QWidget *page = pageStack->currentWidget();

    for (QWidget *w = page->nextInFocusChain(); w != page; w = w->nextInFocusChain()) {
        if (page->isAncestorOf(w) && w->isVisible() && w->isEnabled() && (w->focusPolicy() & Qt::TabFocus)) {
            w->setFocus(Qt::ShortcutFocusReason);
            return;
        }
    }
}


bool HTTraQt::prepareBaseFolder()
{
    if (currentWorkDir.isEmpty()) {
        readSettings(true);
    }

    // A missing parent means an unplugged drive, and a new folder there would hide that.
    if (!QFileInfo::exists(currentWorkDir) && QFileInfo(QFileInfo(currentWorkDir).absolutePath()).isDir()) {
        QDir().mkdir(currentWorkDir);
    }

    refreshMirrors();
    return !checkContinue(false);
}


QString HTTraQt::currentAddress() const
{
    for (const QString &line : prOptions.value("CurrentUrl").toString().split('\n')) {
        if (!line.trimmed().isEmpty()) {
            return line.trimmed();
        }
    }

    return QDir::toNativeSeparators(prOptions.value("CurrentURLList").toString());
}


std::optional<MirrorInfo> HTTraQt::runningMirror() const
{
    if (currentTab != ProgressPage) {
        return std::nullopt;
    }

    MirrorInfo m;
    m.name = currentProject;
    m.dir = currentProjectDir();
    m.url = currentAddress();
    m.category = prOptions.value("Category").toString();
    m.state = SInfo.stat_nsocket == -1 ? MirrorInfo::Scheduled : pauseHeld ? MirrorInfo::Paused : MirrorInfo::Running;
    return m;
}


void HTTraQt::refreshMirrors()
{
    mirrorsPage()->reload(currentWorkDir, runningMirror());
    updateSidebar();
}


void HTTraQt::updateSidebar()
{
    // One mirror's page is part of a list, so its list stays marked.
    const MirrorFilter filter = currentTab == ProgressPage && !listShown ? MirrorFilter{MirrorFilter::Running, QString()}
                                : currentTab == FinalPage ? MirrorFilter() : mirrorsPage()->filter();
    sidebar->setMirrors(currentWorkDir, mirrorsPage()->mirrors(), filter);
}


void HTTraQt::chooseBaseFolder()
{
    const QString dir = QFileDialog::getExistingDirectory(this, translate(_SELECTPATH), QDir::homePath());

    if (dir.isEmpty()) {
        return;
    }

    currentWorkDir = dir;
    userSettings().setValue("WorkDir", dir);
    refreshMirrors();
}


void HTTraQt::showList()
{
    if (currentTab == ProgressPage) {
        listShown = true;
        refreshMirrors();
        showView();
    } else if (currentTab == FinalPage) {
        restartWizard();
    }
}


void HTTraQt::showRunning()
{
    listShown = false;
    updateSidebar();
    showView();
}


void HTTraQt::showView()
{
    const bool form = currentTab >= NewProjPage && currentTab <= ConfirmPage;
    QWidget *page = currentTab == FinalPage ? widgets[FinalPage] : currentTab == ProgressPage && !listShown ? widgets[ProgressPage] : widgets[ListPage];
    const bool changed = pageStack->currentWidget() != page;

    if (changed) {
        pageStack->setCurrentWidget(page);
    }

    if (form && !formOverlay->isVisibleTo(this)) {
        pagesScroll->verticalScrollBar()->setValue(0);
        formOverlay->show();
        optionsTab()->textEdit->setFocus();
    } else if (!form) {
        formOverlay->hide();

        if (changed && page == widgets[ListPage]) {
            mirrorsPage()->table->setFocus();
        }
    }

    buttonsWidget->onButtons(currentTab);
}


void HTTraQt::initSInfo()
{
    SInfo.refresh = 0;
    SInfo.stat_bytes = 0;
    SInfo.stat_time = 0;
    SInfo.lien_n = 0;
    SInfo.lien_tot = 0;
    SInfo.stat_nsocket = 0;
    SInfo.rate = 0;
    SInfo.irate = 0;
    SInfo.ft = 0;
    SInfo.stat_written = 0;
    SInfo.stat_updated = 0;
    SInfo.stat_errors = 0;
    SInfo.stat_back = 0;
}


// Can the mirror be continued?
bool HTTraQt::checkContinue(bool msg)
{
    const QString projectDir = currentWorkDir + "/" + currentProject;

    if (hasMirrorCache(projectDir, "new") || hasMirrorCache(projectDir, "old")) {
        return true;
    }

    if ( msg == true) {
        MessageBox::exec(this, translate(_ERR), translate(_CANTFIND), QMessageBox::Critical);
    }

    return false;
}



void HTTraQt::onEndMirror()
{
    QStringList ext = (QStringList() << "zip" << "dat" << "ndx");
    QString oldName, oldShort;
    QString newName, newShort;
    long int oldSize = -1;
    long int newSize = -1;

    QString projectDir;
    projectDir = currentProjectDir() + "/";

    for (QStringList::iterator iExt = ext.begin(); iExt != ext.end(); ++iExt) {
        QFile oldF;
        QFile newF;
        oldName = projectDir + "hts-cache/old." + (*iExt);
        oldShort = "old."  + (*iExt);
        newName = projectDir + "hts-cache/new." + (*iExt);
        newShort = "new."  + (*iExt);

        oldF.setFileName (oldName);
        newF.setFileName (newName);

        if (oldF.exists() == true && newF.exists() == true ) {
            oldSize = oldF.size();
            newSize = newF.size();
        }

        if (oldSize > 0 && newSize > 0) {
            break;
        }
    }

    if (oldSize == -1) { // nothing to overwrite, project was new
        return;
    }

    if (newSize == -1) {
        MessageBox::exec(this, translate(_ERR), translate(_MIRROR_ERR), QMessageBox::Warning);

        return; // nothing was found
    }
}

void HTTraQt::createActions()
{
    QAction *stepHelpAct = new QAction(this);
    stepHelpAct->setShortcut(QKeySequence(Qt::Key_F1)); // as in WinHTTrack, on macOS too
    connect(stepHelpAct, &QAction::triggered, buttonsWidget, &buttonPanel::onHelp);
    addAction(stepHelpAct);

    // Set the keys here, because a catalog may omit "\tCtrl+N".
    newProjAct->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_N));
    openProjAct->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_O));
    connect(newProjAct, &QAction::triggered, this, &HTTraQt::newProject);

    connect(openProjAct, &QAction::triggered, this, &HTTraQt::openProject);

    connect(delProjAct, &QAction::triggered, this, &HTTraQt::deleteProject);


    browseAct->setShortcut ( tr ( "Ctrl+B" ) );
    connect(browseAct, &QAction::triggered, this, &HTTraQt::browseSites);

    loadDefOptAct->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_L)); // WinHTTrack's accelerators
    connect(loadDefOptAct, &QAction::triggered, this, &HTTraQt::loadDefaultOptions);

    // As in WinHTTrack, F6 and Shift+F6 both go to the other pane, because there are two.
    QAction *paneAct = new QAction(this);
    paneAct->setShortcuts({QKeySequence(Qt::Key_F6), QKeySequence(Qt::SHIFT | Qt::Key_F6)});
    addAction(paneAct);
    connect(paneAct, &QAction::triggered, this, &HTTraQt::switchPane);

    connect(saveOptAct, &QAction::triggered, this, &HTTraQt::saveDefaultOptions);

    connect(resetOptToDefAct, &QAction::triggered, this, &HTTraQt::resetToDefault);

    connect(endNoticeAct, &QAction::toggled, this, [](bool on) {
        userSettings().setValue("EndNotice", on);
    });

    connect(loadOptAct, &QAction::triggered, this, &HTTraQt::loadOptionsFromFile);

    recentMenu = new QMenu(this);
    menuFile->insertMenu(exitAct, recentMenu);
    menuFile->insertSeparator(exitAct);
    connect(recentMenu, &QMenu::triggered, this, &HTTraQt::openRecent);
    rebuildRecentMenu();

    connect(exitAct, &QAction::triggered, this, &HTTraQt::quit);

    connect(saveOptAsAct, &QAction::triggered, this, &HTTraQt::saveOptionsAs);

#ifndef Q_OS_MACOS
    modifyOptAct->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_M)); // Cmd+M is Minimize on macOS
#endif
    connect(modifyOptAct, &QAction::triggered, this, &HTTraQt::modifyOptions);

    connect(pauseOptAct, &QAction::triggered, this, &HTTraQt::pauseTransfer);

    connect(viewLogAct, &QAction::triggered, this, &HTTraQt::viewLog);

    connect(viewErrLogAct, &QAction::triggered, this, &HTTraQt::viewErrorLog);

    connect(viewTransferAct, &QAction::triggered, this, &HTTraQt::viewTransfers);

    connect(hideAct, &QAction::triggered, this, &HTTraQt::hideWindow);

    restAct = new QAction(translate(_OPEN), this);
    connect(restAct, &QAction::triggered, this, &HTTraQt::restoreWindow);

    trayExitAct = new QAction(translate(_EXIT), this);
    trayExitAct->setObjectName("trayExitAct");
    connect(trayExitAct, &QAction::triggered, this, &HTTraQt::trayExit);

    connect(checkAct, &QAction::triggered, this, &HTTraQt::checkUpdates);

    connect(contentAct, &QAction::triggered, this, &HTTraQt::contens);

    connect(stepByStepAct, &QAction::triggered, this, &HTTraQt::stepByStep);

    connect(aboutAct, &QAction::triggered, this, &HTTraQt::about);

    connect(aboutQtAct, &QAction::triggered, this, &HTTraQt::aboutQt);
}


void HTTraQt::createTrayIcon()
{
    trayIconMenu = new QMenu(this);
    trayIconMenu->setObjectName("trayIconMenu");

    // What runs, so that the menu alone answers how far it is.
    QAction *trayStatus = trayIconMenu->addAction(QString());
    trayStatus->setObjectName("trayStatus");
    trayStatus->setEnabled(false);
    trayStatus->setVisible(false);
    connect(trayIconMenu, &QMenu::aboutToShow, trayStatus, [this, trayStatus] {
        trayStatus->setVisible(currentTab == ProgressPage);
        trayStatus->setText(QString(currentProject).replace("&", "&&") + ": " + QString(translate(_UI_OF)).arg(SInfo.lien_n).arg(qMax(0, SInfo.lien_tot - 1)));
    });
    trayIconMenu->addAction(restAct);
    trayIconMenu->addSeparator();

    trayIconMenu->addAction(modifyOptAct);
    trayIconMenu->addAction(viewLogAct);
    trayIconMenu->addAction(viewErrLogAct); // view err log
    trayIconMenu->addSeparator();

    trayIconMenu->addAction(aboutAct); // WinHTTrack's order
    trayIconMenu->addAction(pauseOptAct);
    trayIconMenu->addAction(trayExitAct);

    if (!QSystemTrayIcon::isSystemTrayAvailable()) {
        hideAct->setEnabled(false);
        return;
    }

    QApplication::setQuitOnLastWindowClosed(false);
    trayIcon = new QSystemTrayIcon(this);

    connect(trayIcon, &QSystemTrayIcon::activated, this, &HTTraQt::iconActivated);

    trayIcon->setContextMenu(trayIconMenu);

    trayIcon->setIcon(windowIcon());
}


void HTTraQt::iconActivated(QSystemTrayIcon::ActivationReason reason)
{
    switch (reason) {
        case QSystemTrayIcon::Trigger:
            break;

        case QSystemTrayIcon::DoubleClick:
            emit restoreWindow();
            break;

        case QSystemTrayIcon::MiddleClick:
            break;

        default:
            ;
    }
}


void HTTraQt::hideWindow()
{
    // to system tray
    trayIcon->show();
    hide();
}


void HTTraQt::restoreWindow()
{
    if (trayIcon != nullptr) { // no icon when the desktop has no system tray
        trayIcon->hide();
    }

    setWindowState(windowState() & ~Qt::WindowMinimized); // un-minimize, but leave the maximized flag
    show();
    raise();
    activateWindow();
}


void HTTraQt::sessionEnding()
{
    writeGUISettings(); // the session may end the program without a close event

    if (mirrorStoppable(global_opt, termine, soft_term_requested)) {
        onStopAll();
    }
}


void HTTraQt::trayExit()
{
    if (trayIcon != nullptr && trayIcon->isVisible()) {
        restoreWindow();
    }

    buttonsWidget->onStop();
}


bool HTTraQt::startWindow(const QStringList &args)
{
    return QProcess::startDetached(QCoreApplication::applicationFilePath(), args);
}


void HTTraQt::pauseTransfer()
{
    pauseHeld = pauseOptAct->isChecked();
    reloginQueue.setUserPause(pauseOptAct->isChecked());
}


void HTTraQt::onStopAll()
{
    pauseOptAct->setChecked(false);
    pauseHeld = false; // Stop also ends an engine pause
    abortRelogin();

    // The engine waits for an open question, so answer it.
    for (LinkDialog *d : findChildren<LinkDialog *>()) {
        d->reject();
    }

    requestStop(global_opt, soft_term_requested, termine_requested);
}


void HTTraQt::addDroppedUrls(const QStringList &urls)
{
    if (!MessageBox::ask(this, translate(_QUEST), translate(_ADDURLQ) + urls.join("\n"), translate(_UI_ADD), translate(_CANCEL))) {
        return;
    }

    auto liveOpt = [this]() {
        return mirrorStoppable(global_opt, termine, soft_term_requested) ? global_opt : nullptr;
    };
    auto resume = [this]() {
        reloginQueue.setUserPause(false);
        pauseHeld = false;
    };
    auto done = [this](AddUrlsResult res) {
        pauseTransfer();

        if (res != AddUrlsResult::Added) {
            MessageBox::exec(this, translate(_WARNING), translate(_ADDURLFAIL), QMessageBox::Warning);
        }
    };
    addUrlsToMirror(this, liveOpt, urls, resume, done);
}


void HTTraQt::viewTransfers()
{
    // As in WinHTTrack, this shows the first transfer row, and nothing when it is empty.
    progressTab()->showTransfer(0, 0);
}



// this is only possible, if programm installed in home directory, like firefox
// in other case only display information about update,
void HTTraQt::checkUpdates()
{
    openInBrowser(updateUrl(currentLang));
}


void HTTraQt::contens()
{
    openHelp(helpUrl(helpDirs, helpContentsPage));
}


void HTTraQt::openInBrowser(const QUrl &url)
{
    if (!urlOpener(url)) {
        MessageBox::exec(this, translate(_ERR), translate(_NOBROWSER).arg(url.isLocalFile() ? QDir::toNativeSeparators(url.toLocalFile()) : url.toDisplayString()), QMessageBox::Warning);
    }
}


void HTTraQt::openHelp(const QUrl &url, QWidget *parent)
{
    if (!urlOpener(url)) {
        MessageBox::exec(parent ? parent : this, translate(_ERR), translate(_NOHELP), QMessageBox::Warning);
    }
}


void HTTraQt::addHelpKey(QWidget *dialog, const QUrl &url)
{
    QAction *help = new QAction(dialog);
    help->setShortcut(QKeySequence(Qt::Key_F1));
    connect(help, &QAction::triggered, this, [this, dialog, url]() {
        openHelp(url, dialog);
    });
    dialog->addAction(help);
}


void HTTraQt::stepByStep()
{
    // HTTraQt copies WinHTTrack, so the guide shows its text.
    openHelp(helpUrl(helpDirs, helpGuidePage));
}


void HTTraQt::onQuit()
{
    quit();
}


void HTTraQt::activatePage(int pageNum)
{
    // The title said how the mirror ended.
    if (currentTab == 5) {
        showProjectTitle();
    }

    switch (pageNum) {
        case ListPage:
        case FinalPage:
            break;

        case NewProjPage:
            enterProjectPage();
            break;

        case OptionsPage:
            if (!enterOptionsPage()) {
                return;
            }

            break;

        case ConfirmPage:
            if (!enterConfirmPage()) {
                return;
            }

            break;

        case ProgressPage:
            if (!enterProgressPage()) {
                return;
            }

            break;

        default:
            return;
    }

    currentTab = pageNum;

    // WinHTTrack greys Preferences only during and after a mirror.
    const bool running = pageNum == 4;
    viewLogAct->setEnabled(running);
    viewErrLogAct->setEnabled(running);
    pauseOptAct->setEnabled(running);
    viewTransferAct->setEnabled(running);
    modifyOptAct->setEnabled(running);
    menuPreferences->setEnabled(pageNum < 4);

    if (running) {
        for (int i = 1; i < NStatsBuffer; i++) {
            progressTab()->progressSheet->setRowHidden(i, true);
        }

        listShown = false;
        launch();
    }

    if (pageNum == ListPage || running || pageNum == FinalPage) {
        refreshMirrors();
    }

    showView();
}


void HTTraQt::enterProjectPage()
{
    newProjTab()->editBasePath->setText(currentWorkDir);
    // An unchanged path sends no textChanged, so list the projects made since the page was last shown.
    newProjTab()->rebuildDirList();

    if (!wizardRestarted) { // a new wizard starts with no name, as in WinHTTrack
        newProjTab()->selectProj(currentProject);
    }
}


bool HTTraQt::enterOptionsPage()
{
    if (currentTab == 1) {   // prüfe, ob die parameter i.o. sind: aus NewProjTab
        if (newProjTab()->testIt() == false) {   // projektname muss vorhanden sein
            return false;
        }
    }

    const bool nProj = prepareBaseFolder();

    QString url;
    GetProfile("CurrentUrl", url);
    optionsTab()->textEdit->setPlainText(url);

    QString urlFile;
    GetProfile("CurrentURLList", urlFile);
    optionsTab()->setUrlListFile(urlFile);

    QComboBox *actionBox = optionsTab()->comboAction;

    // Open on the project's saved action, as WinHTTrack does.
    if (actionProject != currentProjectDir()) {
        actionProject = currentProjectDir();
        int savedAction = 0;
        GetProfile("CurrentAction", savedAction);
        actionBox->setCurrentIndex(savedAction >= 0 && savedAction < actionBox->count() ? savedAction : 0);
    }

    if (nProj == false) {
        optionsTab()->updateLastAction();
        getOptions();
    } else {
        // With no cache, only a continue action falls back to Download, as in WinHTTrack.
        if (isContinueAction(actionBox->currentIndex())) {
            actionBox->setCurrentIndex(0);
        }

        getOptions(); // a project not mirrored yet keeps its saved options
    }

    projectChosen = true;
    showProjectTitle();

    // The form now holds what the project saved, so say where that came from.
    const MirrorInfo saved = readMirror(currentProjectDir());
    Banner *banner = optionsTab()->banner;

    if (saved.state == MirrorInfo::NoSettings) {
        banner->hide();
    } else if (saved.lastRun.isValid()) {
        QString icon, word;
        int tone;
        mirrorStateLook(saved.state, &icon, &word, &tone);
        banner->show(Banner::Info, translate(_UI_PROJECT_EXISTS), translate(_UI_EXISTS_RUN).arg(lastRunText(saved.lastRun, QDateTime::currentDateTime()), word));
    } else {
        banner->show(Banner::Info, translate(_UI_PROJECT_EXISTS), translate(_UI_EXISTS_NEW));
    }

    optionsTab()->updateOptionCount();
    return true;
}


void HTTraQt::unsettleProject()
{
    if (currentTab != OptionsPage && currentTab != ConfirmPage) {
        return;
    }

    OptionsTab *form = optionsTab();

    // What the other project saved goes away again, but not what the user typed.
    if (urlPageFromProject) {
        QString url, list;
        GetProfile("CurrentUrl", url);
        GetProfile("CurrentURLList", list);

        if (form->textEdit->toPlainText().trimmed() == url.trimmed()) {
            form->textEdit->clear();
        }

        if (form->urlListFile() == list.trimmed()) {
            form->setUrlListFile(QString());
        }

        form->comboAction->setCurrentIndex(0);

        if (optionsFromProject) {
            initOptions();
            readSettings(true);
        }

        SetProfile("CurrentUrl", QString());
        SetProfile("CurrentURLList", QString());
        SetProfile("CurrentAction", 0);
    }

    optionsFromProject = urlPageFromProject = false;
    projectChosen = false;
    wizardOptionsDir.clear();
    actionProject.clear();
    form->banner->hide();
    form->showLoginCookies(0);
    form->updateOptionCount();
    currentTab = NewProjPage;
    showProjectTitle();
    buttonsWidget->onButtons(currentTab);
}


bool HTTraQt::settleProject()
{
    if (currentTab == OptionsPage || currentTab == ConfirmPage) {
        const QString name = newProjTab()->comboProjName->currentText();
        const QString base = newProjTab()->editBasePath->text();

        if (base == currentWorkDir && (name == currentProject || usableProjectName(base, name) == currentProject)) {
            return true;
        }

        unsettleProject();
    }

    if (currentTab != NewProjPage) {
        return false;
    }

    OptionsTab *form = optionsTab();
    const QString typed = form->textEdit->toPlainText();
    const QString list = form->urlListFile();
    const int action = form->comboAction->currentIndex();
    const bool saved = newProjTab()->namesSavedProject();
    activatePage(OptionsPage);

    if (currentTab != OptionsPage) {
        return false;
    }

    if (saved) {
        const QStringList known = form->textEdit->toPlainText().split('\n');
        QStringList added;

        for (const QString &line : typed.split('\n')) {
            if (!line.trimmed().isEmpty() && !known.contains(line.trimmed())) {
                added << line.trimmed();
            }
        }

        if (!added.isEmpty()) {
            form->appendUrls(added);
        }

        if (form->urlListFile().isEmpty()) {
            form->setUrlListFile(list);
        }
    } else {
        form->textEdit->setPlainText(typed);
        form->setUrlListFile(list);
        form->comboAction->setCurrentIndex(isContinueAction(action) && !checkContinue(false) ? 0 : action);
    }

    buttonsWidget->updateFooter();
    return true;
}


bool HTTraQt::startForm()
{
    if (currentTab < NewProjPage || currentTab > ConfirmPage) {
        return false;
    }

    if (optionsTab()->checkAddresses() > 0) {
        optionsTab()->textEdit->setFocus();
        return false;
    }

    const bool unknown = currentTab == NewProjPage;
    const bool saved = newProjTab()->namesSavedProject();

    // The name turned out to be a saved project, so the user looks at what it holds before it starts.
    if (!settleProject() || (unknown && saved)) {
        return false;
    }

    currentTab = OptionsPage; // so that the checks run again after a refusal
    activatePage(ConfirmPage);

    if (currentTab == ConfirmPage) {
        activatePage(ProgressPage);
    }

    if (currentTab != ProgressPage) {
        currentTab = OptionsPage;
        buttonsWidget->onButtons(currentTab);
        return false;
    }

    return true;
}


bool HTTraQt::saveForm()
{
    const bool unknown = currentTab == NewProjPage;
    const bool saved = newProjTab()->namesSavedProject();

    if (!settleProject() || (unknown && saved)) {
        return false;
    }

    if (optionsTab()->hasAddresses()) {
        currentTab = OptionsPage;
        activatePage(ConfirmPage);

        if (currentTab != ConfirmPage) {
            return false;
        }

        currentTab = OptionsPage;
    }

    getMainOptionsFromGUI();

    if (!writeSettings(false)) {
        return false;
    }

    rememberProject();
    writeLoginBundles();
    buildTopIndex(); // as WinHTTrack does, so the new project shows in the base folder's index
    restartWizard();
    return true;
}


bool HTTraQt::enterConfirmPage()
{
    if (currentTab == 2) {
        if (optionsTab()->testIt() == false) {
            return false;
        }

        const int action = optionsTab()->comboAction->currentIndex();

        if (isContinueAction(action) && !checkContinue(true)) {
            return false;
        }
    }

    QString url = optionsTab()->textEdit->toPlainText();
    SetProfile("CurrentUrl", url);

    QString urlFile = optionsTab()->urlListFile();
    SetProfile("CurrentURLList", urlFile);


    getMainOptionsFromGUI();

    return true;
}


bool HTTraQt::enterProgressPage()
{
    if (!launchChecksPass()) {
        return false;
    }

    // The one save before a launch: nothing is copied into the project, and no engine runs, without it.
    if (!writeSettings(false)) {
        return false;
    }

    rememberProject();

    if (!resetOptionsLog(currentProjectDir())) {
        MessageBox::exec(this, translate(_ERR), translate(_FILE_NOT_SAVED).arg(QDir::toNativeSeparators(currentProjectDir() + "/hts-cache/doit.log")), QMessageBox::Warning);
        return false;
    }

    return true;
}


bool HTTraQt::launchChecksPass()
{
    // Refuse before leaving the confirm page.
    if (cmdArgumentsOptions(optionsTab()->comboAction->currentIndex()).isEmpty()) {
        MessageBox::exec(this, translate(_ERR), "The engine could not read the project settings. "
                         "Check the proxy address and port, "
                         "and keep each setting under 32000 bytes.", QMessageBox::Critical);
        return false;
    }

    // an address word the engine refuses aborts the mirror, so name it while the box can be edited
    QString url;
    GetProfile("CurrentUrl", url);
    const QString word = refusedLaunchWord(url, translate(_LAUNCH_WORD_CUT));

    if (!word.isEmpty()) {
        MessageBox::execWords(this, translate(_ERR), translate(_LAUNCH_URL_REFUSED), launchWordList({word}, translate(_AND_MORE)));
        return false;
    }

    // the box may come from a project made elsewhere
    const QStringList dangerous = dangerousLaunchWords(url, translate(_LAUNCH_WORD_CUT));

    if (!dangerous.isEmpty()) {
        MessageBox::execWords(this, translate(_ERR), translate(_LAUNCH_URL_DANGEROUS), launchWordList(dangerous, translate(_AND_MORE)));
        return false;
    }

    QString rules;
    GetProfile("WildCardFilters", rules);
    const QStringList dangerousRules = dangerousLaunchWords(rules, translate(_LAUNCH_WORD_CUT));

    if (!dangerousRules.isEmpty()) {
        MessageBox::execWords(this, translate(_ERR), translate(_LAUNCH_RULES_DANGEROUS), launchWordList(dangerousRules, translate(_AND_MORE)));
        return false;
    }

    const QStringList dropped = droppedProfileWords();

    if (!dropped.isEmpty()
            && !MessageBox::askWords(this, translate(_QUEST), translate(_PROFILE_DROPPED),
                                     launchWordList(dropped, QString(), dropped.size()), translate(_START_ANYWAY))) {
        return false;
    }

    if (userStructureDropped()) { // as WinHTTrack, warn, then mirror with the default naming
        MessageBox::exec(this, translate(_WARNING), translate(_USERDEF_DROPPED), QMessageBox::Warning);
    }

    if (!startEngineNetwork()) {
        MessageBox::exec(this, translate(_ERR), translate(_WINSOCK_FAILED), QMessageBox::Critical);
        return false;
    }

    return true;
}


void HTTraQt::viewLog()
{
    showLogWindow(false);
}


void HTTraQt::viewErrorLog()
{
    showLogWindow(true);
}


void HTTraQt::notifyMirrorEnd()
{
    if (!endNoticeAct->isChecked()) {
        return;
    }

    QApplication::beep();
    QApplication::alert(this);

    if (trayIcon != nullptr && trayIcon->isVisible() && finalTab()->lastEnd()) {
        QString title = translate(mirrorEndTitleId(*finalTab()->lastEnd()));
        const QString text = QString(translate(_UI_NOTICE_TEXT)).arg(currentProject, QString::number(SInfo.stat_written), byteCountText(SInfo.stat_bytes));
        trayIcon->showMessage(title.section('\n', 0, 0), text);
    }
}


void HTTraQt::showLogWindow(bool errors, const QString &project)
{
    const QString dir = project.isEmpty() ? currentProjectDir() : project;

    if (logWindow != nullptr && logWindowDir == dir) {
        logWindow->showLog(errors);
        logWindow->setWindowState(logWindow->windowState() & ~Qt::WindowMinimized);
        logWindow->raise();
        logWindow->activateWindow();
        return;
    }

    if (QFile::exists(dir + "/hts-log.txt") || QFile::exists(dir + "/hts-err.txt")) {
        if (logWindow != nullptr) { // another project's log
            logWindow->close();
        }

        LogDialog *dialog = new LogDialog(dir, errors, this);
        addHelpKey(dialog, helpUrl(helpDirs, helpContentsPage));
        dialog->setAttribute(Qt::WA_DeleteOnClose);
        dialog->show();
        logWindow = dialog;
        logWindowDir = dir;
        return;
    }

    QString l = translate(_NOLOGFILES);
    l.replace("%s", QFileInfo(dir).fileName());
    MessageBox::exec(this, translate(_ERROR), l, QMessageBox::Warning);
}

void HTTraQt::quit()
{
    if (!quitConfirmed) {
        // Ask only when a mirror would stop, or when the form holds something the user would lose.
        const bool form = currentTab >= NewProjPage && currentTab <= ConfirmPage;
        const bool ask = mth != nullptr || currentTab == ProgressPage || (form && (newProjTab()->hasName() || optionsTab()->hasAddresses()));

        // A second Exit can confirm while this box is open, and must not press Stop twice.
        if (ask && (!MessageBox::ask(this, translate(_QUIT), translate(_REALLYQUIT) + (mth != nullptr ? "\n" + translate(_UI_STOP_HELP) : QString()),
                                     translate(_UI_QUIT), translate(mth != nullptr ? _UI_KEEP_RUNNING : _CANCEL))
                    || quitConfirmed)) {
            return;
        }

        writeGUISettings();
        quitConfirmed = true;
    }

    // The engine must end the mirror itself, so that the next run can continue it.
    if (mth != nullptr) {
        onStopAll();
        return;
    }

    qApp->quit();
}


void HTTraQt::changeEvent(QEvent *event)
{
    QMainWindow::changeEvent(event);

    // Another window or program may have changed the projects.
    if (event->type() == QEvent::ActivationChange && isActiveWindow() && pageStack != nullptr) {
        refreshMirrors();
    }
}


void HTTraQt::closeEvent(QCloseEvent* ce)
{
    // Qt 6 sends this event again from qApp->quit().
    if (quitConfirmed && mth == nullptr) {
        ce->accept();
        return;
    }

    ce->ignore();
    quit();
}


void HTTraQt::aboutQt()
{
    QMessageBox::aboutQt(this, PROGRAM_NAME);
}


void HTTraQt::linkBanner(QLabel *banner)
{
    banner->setCursor(Qt::PointingHandCursor);
    banner->installEventFilter(this);
}


bool HTTraQt::eventFilter(QObject *watched, QEvent *event)
{
    if (event->type() == QEvent::MouseButtonRelease && static_cast<QMouseEvent *>(event)->button() == Qt::LeftButton) {
        openInBrowser(QUrl(HTTRACK_STR));
        return true;
    }

    return QMainWindow::eventFilter(watched, event);
}


void HTTraQt::about()
{
    AboutDialog ad(this);
    addHelpKey(&ad, helpUrl(helpDirs, helpContentsPage));
    ad.exec();
}
