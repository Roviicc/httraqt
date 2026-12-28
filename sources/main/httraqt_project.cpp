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
#include <QDragEnterEvent>
#include <QDragMoveEvent>
#include <QDropEvent>
#include <QFileDialog>
#include <QFileInfo>
#include <QMimeData>
#include <QSettings>
#include "includes/httraqt.h"
#include "includes/NewProjTab.h"
#include "includes/usersettings.h"
#include "includes/resourcedirs.h"
#include "includes/translator.h"
#include "includes/projectfiles.h"
#include "includes/OptionsTab.h"
#include "includes/ConfirmTab.h"
#include "includes/FinalTab.h"
#include "includes/MirrorsPage.h"
#include "includes/droppedurls.h"
#include "includes/uikit.h"
#include "../options/includes/OptionsDialog.h"
#include <QComboBox>
#include <QTextEdit>


QString HTTraQt::heldProjectDir() const
{
    const bool form = currentTab == NewProjPage || currentTab == OptionsPage || currentTab == ConfirmPage;
    return windowBusy() || (form && projectChosen) ? currentProjectDir() : QString();
}


bool HTTraQt::windowBusy() const
{
    return mth != nullptr || currentTab == ProgressPage;
}


void HTTraQt::newProject()
{
    // As in WinHTTrack, a window where no project name was chosen yet is reused.
    if (!heldProjectDir().isEmpty()) {
        windowStarter({});
        return;
    }

    resetForm();
    activatePage(NewProjPage);
    showProjectTitle();
}


static QString projectFilter()
{
    return "HTTrack project (*.whtt winprofile.ini linprofile.ini)";
}


/// Returns the project @p path names, or shows "File not found!" and returns nothing.
static std::optional<ProjectRef> findProjectOrWarn(QWidget *parent, const QString &path)
{
    const std::optional<ProjectRef> project = projectFromPath(path);

    if (!project || (!QFileInfo::exists(project->whtt()) && !isProjectDir(*project))) {
        MessageBox::exec(parent, cTranslator::translate(_ERR), cTranslator::translate(_FILENOTFOUND) + "\n" + QDir::toNativeSeparators(path), QMessageBox::Warning);
        return std::nullopt;
    }

    return project;
}


void HTTraQt::openProject()
{
    const QString path = QFileDialog::getOpenFileName(this, QString(translate(_OPENPROJ)).remove('&').section('\t', 0, 0),
                         currentWorkDir, projectFilter());

    if (!path.isEmpty()) {
        openProjectPath(path);
    }
}


bool HTTraQt::openProjectPath(const QString &path)
{
    const std::optional<ProjectRef> project = findProjectOrWarn(this, path);

    if (!project) {
        return false;
    }

    // A window that holds a project opens another one in a new window.
    const QString held = heldProjectDir();

    if (!held.isEmpty()) {
        if (QDir::cleanPath(project->dir()) == QDir::cleanPath(held)) {
            return true;
        }

        return windowStarter(QStringList(path));
    }

    resetForm();
    currentTab = ListPage;
    newProjTab()->showProject(*project);
    addToRecent(project->whtt());
    activatePage(NewProjPage);
    activatePage(OptionsPage);
    return currentTab == OptionsPage;
}


bool HTTraQt::takesProjectDrop(const QDropEvent *event) const
{
    const QList<QUrl> urls = event->mimeData()->urls();

    if (urls.isEmpty()) {
        return false;
    }

    // WinHTTrack's main frame takes files only.
    for (const QUrl &url : urls) {
        if (!url.isLocalFile()) {
            return false;
        }
    }

    // The form and the running mirror have their own drop target.
    if (formOverlay->isVisible()) {
        return false;
    }

    if (currentTab != ProgressPage || listShown) {
        return true;
    }

    const QWidget *page = widgets[ProgressPage];
    return !page->rect().contains(page->mapFrom(this, event->position().toPoint()));
}


// The addresses that a drop on the list would start a project with.
static QStringList listDrop(const QDropEvent *event)
{
    return droppedUrls(event->mimeData());
}


void HTTraQt::dragEnterEvent(QDragEnterEvent *event)
{
    dragMoveEvent(event);
}


void HTTraQt::dragMoveEvent(QDragMoveEvent *event)
{
    if (takesProjectDrop(event)) {
        event->acceptProposedAction();
        return;
    }

    const QStringList urls = currentTab == ListPage ? listDrop(event) : QStringList();

    if (urls.isEmpty()) {
        event->ignore();
        return;
    }

    mirrorsPage()->showDrop(urls.first());
    event->acceptProposedAction();
}


void HTTraQt::dragLeaveEvent(QDragLeaveEvent *event)
{
    mirrorsPage()->showDrop(QString());
    QMainWindow::dragLeaveEvent(event);
}


void HTTraQt::dropEvent(QDropEvent *event)
{
    if (!takesProjectDrop(event)) {
        const QStringList urls = currentTab == ListPage ? listDrop(event) : QStringList();
        mirrorsPage()->showDrop(QString());

        if (!urls.isEmpty()) {
            event->acceptProposedAction();
            activateWindow();
            newProject();
            optionsTab()->appendUrls(urls);
        }

        return;
    }

    QStringList paths;

    for (const QUrl &url : event->mimeData()->urls()) {
        paths << url.toLocalFile();
    }

    event->acceptProposedAction();
    activateWindow();

    // Open after the drop returns, so an error box does not block the drag source.
    QTimer::singleShot(0, this, [this, paths]() {
        for (const QString &path : paths) {
            openProjectPath(path);
        }
    });
}


void HTTraQt::deleteProject()
{
    const QString path = QFileDialog::getOpenFileName(this, QString(translate(_DELPROJ)).remove('&'), currentWorkDir, projectFilter());

    if (!path.isEmpty()) {
        deleteProjectPath(path);
    }
}


void HTTraQt::deleteProjectPath(const QString &path)
{
    const std::optional<ProjectRef> project = findProjectOrWarn(this, path);

    if (!project) {
        return;
    }

    const bool isOpen = QDir::cleanPath(project->dir()) == QDir::cleanPath(currentProjectDir());

    if (isOpen && (windowBusy() || currentTab == OptionsPage || currentTab == ConfirmPage)) {
        MessageBox::exec(this, translate(_ERR), translate(_DELETEERR) + "\n" + QDir::toNativeSeparators(project->dir()), QMessageBox::Warning);
        return;
    }

    const QString shown = QDir::toNativeSeparators(isProjectDir(*project) ? project->dir() : project->whtt());

    if (!MessageBox::ask(this, translate(_QUEST), translate(_DELETECONF) + "\n" + shown + "\n\n" + translate(_UI_DELETE_HELP), translate(_UI_DELETE), translate(_CANCEL), true)) {
        return;
    }

    // A new project at the same path must not find this one's login.
    forgetProjectLogin(project->dir());
    QString failed;

    if (!removeProject(*project, &failed)) {
        MessageBox::exec(this, translate(_ERR), translate(_DELETEERR) + "\n" + QDir::toNativeSeparators(failed), QMessageBox::Warning);
    }

    rebuildRecentMenu();

    if (isOpen && currentTab == FinalPage) {
        restartWizard();
    } else if (currentTab == NewProjPage) {
        activatePage(NewProjPage);
    } else {
        refreshMirrors();
    }
}


void HTTraQt::browseMirror(const QString &dir)
{
    const QString index = dir + "/index.html";

    if (QFileInfo::exists(index)) {
        openInBrowser(QUrl::fromLocalFile(index));
        return;
    }

    QString text = translate(_NOINDEXFILE);
    text.replace("%s", QDir::toNativeSeparators(dir));
    MessageBox::exec(this, translate(_ERROR), text, QMessageBox::Warning);
}


void HTTraQt::showPastMirror(const QString &dir)
{
    resetForm();
    currentWorkDir = QFileInfo(dir).absolutePath();
    currentProject = QFileInfo(dir).fileName();
    projectChosen = true;
    showProjectTitle();
    finalTab()->showPast(readMirror(dir));
    currentTab = ListPage;
    activatePage(FinalPage);
}


void HTTraQt::editSavedOptions(const QString &dir, int page)
{
    const QString project = currentProject;
    const QString base = currentWorkDir;
    currentWorkDir = QFileInfo(dir).absolutePath();
    currentProject = QFileInfo(dir).fileName();
    initOptions();
    readSettings(false);
    OptionsDialog dialog(this);
    dialog.showPage(page);

    if (dialog.exec() == QDialog::Accepted) {
        writeSettings(false);
    }

    // The next project starts from the defaults again.
    initOptions();
    readSettings(true);
    wizardOptionsDir.clear();
    currentWorkDir = base;
    currentProject = project;
    refreshMirrors();
}


void HTTraQt::mirrorAction(int action, const QString &dir)
{
    const bool running = windowBusy() && QDir::cleanPath(dir) == QDir::cleanPath(currentProjectDir());

    switch (action) {
        case MirrorsPage::Show: {
            if (running) {
                showRunning();
                return;
            }

            const MirrorInfo mirror = readMirror(dir);

            if (!windowBusy() && mirror.lastRun.isValid()) {
                showPastMirror(dir);
            } else {
                openProjectPath(dir);
            }

            return;
        }

        case MirrorsPage::Continue:
        case MirrorsPage::Update: {
            const bool ran = hasMirrorCache(dir) || hasMirrorCache(dir, "old");
            const bool here = !windowBusy();

            // With nothing to update, the form opens for the missing part. Another window shows it too.
            if (openProjectPath(dir) && here && ran && optionsTab()->hasAddresses()) {
                optionsTab()->comboAction->setCurrentIndex(action == MirrorsPage::Continue ? LAST_ACTION - 1 : LAST_ACTION);
                startForm();
            }

            return;
        }

        case MirrorsPage::Browse:
            browseMirror(dir);
            return;

        case MirrorsPage::OpenFolder:
            openInBrowser(QUrl::fromLocalFile(dir));
            return;

        case MirrorsPage::ModifyOptions:
        case MirrorsPage::ChangeLimits:
            if (running) {
                modifyOptions();
            } else if (windowBusy()) {
                openProjectPath(dir); // in a window of its own, because this one holds the running mirror's options
            } else {
                editSavedOptions(dir, action == MirrorsPage::ChangeLimits ? OptionsDialog::LimitsPage : 0);
            }

            return;

        case MirrorsPage::ViewLog:
            showLogWindow(false, dir);
            return;

        case MirrorsPage::Delete:
            deleteProjectPath(dir);
            return;

        default:
            return;
    }
}


QString HTTraQt::endLine(int textId)
{
    return translate(textId).section('\n', 0, 0);
}


void HTTraQt::showEndTitle(MirrorEnd end)
{
    showTitle(endLine(mirrorEndTitleId(end)));
}


void HTTraQt::showTitle(const QString &text)
{
    const QString project = projectChosen ? currentProject + ".whtt" : translate(_NEWPROJECT);
    setWindowTitle(text + " - [" + project + "]");
}


void HTTraQt::showProjectTitle()
{
    showTitle(PROGRAM_TITLE);
}


void HTTraQt::resetForm()
{
    OptionsTab *form = optionsTab();
    newProjTab()->clearEntry();
    form->textEdit->clear();
    form->setUrlListFile(QString());
    form->showLoginCookies(0);
    form->banner->hide();
    form->checkAddresses();
    form->comboAction->setCurrentIndex(0);
    confirmTab()->clearSchedule();

    wizardRestarted = true;
    projectChosen = false;
    wizardOptionsDir.clear();
    actionProject.clear();
    optionsFromProject = urlPageFromProject = false;
    initOptions();
    readSettings(true);
    form->updateOptionCount();
}


void HTTraQt::restartWizard()
{
    resetForm();
    activatePage(ListPage);
    showProjectTitle();
}


void HTTraQt::rememberProject()
{
    const ProjectRef project{currentWorkDir, currentProject};

    if (!writeProjectFile(project)) {
        qWarning() << "cannot write" << project.whtt();
        return;
    }

    addToRecent(project.whtt());
}


void HTTraQt::addToRecent(const QString &whtt)
{
    QSettings s = userSettings();
    s.setValue("RecentProjects", addRecentProject(s.value("RecentProjects").toStringList(), QDir::cleanPath(whtt), 4));
    rebuildRecentMenu();
}


void HTTraQt::rebuildRecentMenu()
{
    QSettings s = userSettings();
    QStringList recent;

    for (const QString &whtt : s.value("RecentProjects").toStringList()) {
        if (QFileInfo::exists(whtt)) {
            recent << whtt;
        }
    }

    if (s.contains("RecentProjects")) {
        s.setValue("RecentProjects", recent);
    }

    recentMenu->clear();

    for (int i = 0; i < recent.size(); i++) {
        QAction *act = recentMenu->addAction(QString("&%1 %2").arg(i + 1).arg(QDir::toNativeSeparators(recent.at(i))));
        act->setData(recent.at(i));
    }

    recentMenu->setEnabled(!recent.isEmpty());
}


void HTTraQt::openRecent(QAction *act)
{
    openProjectPath(act->data().toString());
}


void HTTraQt::browseSites()
{
    // WinHTTrack shows the base path's index, not the open project's.
    const QString base = currentTab == 1 ? newProjTab()->editBasePath->text() : currentWorkDir;
    const QString top = browseIndex(base);
    openInBrowser(QUrl::fromLocalFile(top.isEmpty() ? base : top));
}


void HTTraQt::buildTopIndex()
{
    httrackp *opt = hts_create_opt();
    hts_log_off(opt);
    hts_buildtopindex(opt, QFile::encodeName(currentWorkDir).constData(), "");
    hts_free_opt(opt);
}
