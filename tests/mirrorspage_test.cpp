// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Xavier Roche

// The list of mirrors: what it reads from the project folders, the filters, the search, the menu of a row, F6 and drops.

#include <cstdio>
#include <QAction>
#include <QApplication>
#include <QDir>
#include <QFile>
#include <QLineEdit>
#include <QMenu>
#include <QPushButton>
#include <QStandardPaths>
#include <QTableView>
#include <QTest>
#include "httraqt.h"
#include "FinalTab.h"
#include "MirrorsPage.h"
#include "ProgressTab.h"
#include "Sidebar.h"
#include "check.h"
#include "testdir.h"
#include "theme.h"

namespace
{
void write(const QString &path, const QByteArray &text)
{
    QDir().mkpath(QFileInfo(path).path());
    QFile f(path);
    expect(f.open(QIODevice::WriteOnly) && f.write(text) == text.size(), "write a project file");
}

QStringList names(const MirrorsPage *page)
{
    QStringList list;
    const QAbstractItemModel *model = page->table->model();

    for (int row = 0; row < model->rowCount(); row++) {
        list << model->index(row, MirrorModel::Name).data().toString();
    }

    return list;
}

const MirrorInfo *find(const MirrorsPage *page, const QString &name)
{
    for (const MirrorInfo &m : page->mirrors()) {
        if (m.name == name) {
            return &m;
        }
    }

    return nullptr;
}

QStringList menuTexts(MirrorsPage *page, const QString &name)
{
    QStringList list;
    QMenu *menu = page->rowMenu(*find(page, name));

    for (const QAction *a : menu->actions()) {
        if (a->isEnabled() && !a->isSeparator()) {
            list << a->text().remove('&');
        }
    }

    delete menu;
    return list;
}
}

int main(int argc, char **argv)
{
    QStandardPaths::setTestModeEnabled(true);
    QApplication qapp(argc, argv);

    QLocale::setDefault(QLocale::c()); // a US system writes 9:12 AM
    const QDateTime now(QDate(2026, 3, 10), QTime(12, 0));
    expect(lastRunText(QDateTime(QDate(2026, 3, 10), QTime(9, 12)), now) == "Today, 09:12", "a run of today");
    expect(lastRunText(QDateTime(QDate(2026, 3, 9), QTime(18, 40)), now) == "Yesterday, 18:40", "a run of yesterday");
    expect(lastRunText(QDateTime(), now) == "-", "no run");

    const QString base = testDir() + "/mirrorspage-base";
    QDir(base).removeRecursively();
    write(base + "/done/hts-cache/winprofile.ini", "Category=News\nCurrentUrl=http://done.test/\n");
    write(base + "/done/hts-cache/new.zip", "x");
    write(base + "/done/hts-log.txt", "log\nHTTrack Website Copier/3.52-0 mirror complete in 31 seconds: no errors; 32 links scanned, 31 files written (120.5KiB) received at 3.8KiB/s\n");
    write(base + "/cut/hts-cache/winprofile.ini", "Category=Art\nCurrentUrl=http://cut.test/%0d%0ahttp://second.test/\n");
    write(base + "/cut/hts-cache/new.zip", "x");
    write(base + "/cut/hts-cache/interrupted.lock", "");
    write(base + "/fresh/hts-cache/winprofile.ini", "CurrentUrl=http://fresh.test/\n");
    write(base + "/bare/hts-cache/new.zip", "x");
    QDir().mkpath(base + "/not-a-project");

    HTTraQt *app = new HTTraQt(0, Qt::Window);
    app->resize(1180, 720);
    app->show();
    app->activateWindow();
    expect(QTest::qWaitForWindowActive(app), "the window becomes active");
    app->currentWorkDir = base;
    app->activatePage(HTTraQt::ListPage);
    MirrorsPage *page = app->mirrorsPage();

    expect(page->mirrors().size() == 4, "the list holds the projects, and no other folder");
    const MirrorInfo *cut = find(page, "cut");
    expect(cut != nullptr && cut->state == MirrorInfo::Interrupted && cut->url == "http://cut.test/" && cut->moreUrls == 1 && cut->category == "Art",
           "an interrupted project with two addresses");
    expect(find(page, "done")->state == MirrorInfo::Finished, "a finished project");
    expect(find(page, "fresh")->state == MirrorInfo::NotStarted, "a project that never ran");
    expect(find(page, "bare")->state == MirrorInfo::NoSettings, "a copy made by the command line");

    // Filters and search.
    page->setFilter(MirrorFilter{MirrorFilter::Interrupted, QString()});
    expect(names(page) == QStringList{"cut"}, "the Interrupted list");
    expect(app->sidebar->interruptedItem->count() == 1 && app->sidebar->allItem->count() == 4, "the sidebar counts the projects");
    expect(app->sidebar->interruptedItem->isChecked() && !app->sidebar->allItem->isChecked(), "the sidebar marks the list shown");
    page->setFilter(MirrorFilter{MirrorFilter::Category, "News"});
    expect(names(page) == QStringList{"done"}, "the list of a category");
    page->setFilter(MirrorFilter());
    page->startSearch();
    page->searchEdit->setText("SECOND");
    expect(names(page).isEmpty(), "the search reads the first address only");
    page->searchEdit->setText("fresh.test");
    expect(names(page) == QStringList{"fresh"}, "the search finds an address");
    page->searchEdit->setText("art cut");
    expect(names(page) == QStringList{"cut"}, "each word may match another column");
    page->searchEdit->clear();

    // What a row offers fits its state.
    expect(menuTexts(page, "cut").contains("Continue") && !menuTexts(page, "done").contains("Continue"), "only an interrupted mirror continues");
    expect(menuTexts(page, "done").contains("Update"), "a finished mirror updates");

    // F6 goes from the sidebar to the list, and back.
    app->sidebar->focusCurrent();
    expect(app->sidebar->isAncestorOf(app->focusWidget()), "the sidebar takes the focus");
    QTest::keyClick(app->focusWidget(), Qt::Key_F6);
    expect(page->isAncestorOf(app->focusWidget()), "F6 goes to the list");
    QTest::keyClick(app->focusWidget(), Qt::Key_F6);
    expect(app->sidebar->isAncestorOf(app->focusWidget()), "F6 goes back to the sidebar");

    // A past mirror opens with what its log says.
    app->mirrorAction(MirrorsPage::Show, base + "/done");
    expect(app->currentTab == HTTraQt::FinalPage && app->currentProject == "done", "a finished project opens its result");
    expect(!app->finalTab()->label4->isHidden() && app->finalTab()->continueButton->isHidden(), "it offers to browse the copy");
    app->showList();
    expect(app->currentTab == HTTraQt::ListPage, "All mirrors goes back to the list");
    app->mirrorAction(MirrorsPage::Show, base + "/cut");
    expect(!app->finalTab()->continueButton->isHidden(), "an interrupted project offers to continue");
    app->showList();

    // A base folder that is gone says so, and an empty one invites to start.
    app->currentWorkDir = base + "/gone";
    app->refreshMirrors();
    expect(page->baseMissing() && !page->table->isVisible(), "a missing base folder shows no list");
    QDir().mkpath(base + "/gone");
    app->refreshMirrors();
    expect(!page->baseMissing() && page->mirrors().isEmpty() && !page->table->isVisible(), "an empty base folder shows no list");

    // The theme applies at once and is kept.
    const QColor light = Theme::color(Theme::Canvas);
    Theme::setMode(Theme::Dark);
    expect(Theme::isDark() && Theme::color(Theme::Canvas).lightness() < 60 && light.lightness() > 200, "the dark theme has a dark background");
    Theme::setMode(Theme::Light);
    expect(!Theme::isDark() && Theme::color(Theme::Canvas) == light, "and the light one comes back");

    delete app;

    if (failures == 0) {
        std::printf("mirrorspage: all checks passed\n");
    }

    return exitCode();
}
