// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Xavier Roche

// Checks the main window: Quit, File > New, accelerators, no toolbar, the icon, and the form's buttons.
// With the argument "start", the window is closed on the list instead.

#include <cstdio>
#include <cstdlib>
#include <QAbstractButton>
#include <QApplication>
#include <QComboBox>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QScrollArea>
#include <QScrollBar>
#include <QStandardPaths>
#include <QTextEdit>
#include <QTimer>
#include <QToolBar>
#include "httraqt.h"
#include "buttonPanel.h"
#include "uikit.h"
#include "testdir.h"

namespace
{
enum Page { Start, NewProject, Options, Confirm }; // order of HTTraQt::widgets
enum Step { NewOnList, NewOnForm, CloseEmptyForm, CloseTypedForm, StayInForm, NewAfterProject, Quitting };

HTTraQt *app;
int step = NewOnList;
QElapsedTimer sinceStep;
QString spawned; // a second program creates this file

[[noreturn]] void fail(const char *why)
{
    std::printf("FAIL: step %d: %s\n", step, why);
    std::fflush(nullptr);
    std::_Exit(1);
}

void next()
{
    step++;
    sinceStep.restart();
}

QMessageBox *question()
{
    return qobject_cast<QMessageBox *>(QApplication::activeModalWidget());
}

QComboBox *projectBox(const char *name)
{
    return app->widgets[NewProject]->findChild<QComboBox *>(name);
}

QTextEdit *urlBox()
{
    return app->widgets[Options]->findChild<QTextEdit *>("textEdit");
}

/// Start needs a usable project name and an address.
void checkStartButton()
{
    QPushButton *start = app->buttonsWidget->nextButton;
    QPushButton *save = app->buttonsWidget->saveButton;
    QLineEdit *basePath = app->widgets[NewProject]->findChild<QLineEdit *>("editBasePath");
    projectBox("comboProjName")->setEditText("usable");

    if (start->isEnabled() || !save->isEnabled()) {
        fail("without an address, Start is not greyed, or Save is");
    }

    urlBox()->setPlainText("http://127.0.0.1:1/");

    if (!start->isEnabled()) {
        fail("Start stays greyed with a name and an address");
    }

    for (const char *name : {"", "  ", ".."}) {
        projectBox("comboProjName")->setEditText(name);

        if (start->isEnabled() || save->isEnabled()) {
            fail("Start or Save is not greyed without a usable name");
        }
    }

    // " ." is a project in the old base folder only, and the form must judge the typed one.
    const QString oldBase = basePath->text();
    QDir().mkpath(app->currentWorkDir + "/ ./hts-cache");
    basePath->setText(app->currentWorkDir + "/missing");
    projectBox("comboProjName")->setEditText(" .");
    const bool greyed = !start->isEnabled();
    QDir(app->currentWorkDir + "/ .").removeRecursively();
    projectBox("comboProjName")->setEditText("");
    basePath->setText(oldBase);
    urlBox()->clear();

    if (!greyed) {
        fail("the form judged the name against another base folder than the typed one");
    }
}

/// Everything in the form is in reach, and its buttons are always in view.
void checkForm()
{
    if (app->pagesScroll->horizontalScrollBar()->isVisible()) {
        fail("the form scrolls across");
    }

    for (QWidget *button : {app->buttonsWidget->stopButton, app->buttonsWidget->nextButton}) {
        if (!app->rect().contains(QRect(button->mapTo(app, QPoint(0, 0)), button->size()))) {
            fail("a button of the form is out of view");
        }
    }

    if (urlBox()->viewport()->height() < 3 * urlBox()->fontMetrics().lineSpacing()) {
        fail("the address box shows fewer than three lines");
    }
}

/// Closes the window and answers No to the question, which must come.
bool closeAndRefuse(bool closed, const char *why)
{
    if (!closed) {
        QTimer::singleShot(0, app, &QWidget::close);
        return false;
    }

    if (QMessageBox *q = question()) {
        q->button(QMessageBox::No)->click();
        return true;
    }

    if (sinceStep.elapsed() >= 3000) {
        fail(why);
    }

    return false;
}

void tick(const QString &base)
{
    if (sinceStep.elapsed() > 30000) {
        fail("timed out");
    }

    switch (step) {
    case NewOnList:
        app->newProjAct->trigger();

        if (app->currentTab != NewProject || !app->formOverlay->isVisible()) {
            fail("New on the list did not open the form");
        }

        projectBox("comboProjName")->setEditText("halftyped");
        projectBox("comboProjCat")->setEditText("halfcat");
        app->newProjAct->trigger();
        next();
        break;

    case NewOnForm:
        if (sinceStep.elapsed() < 1500) {
            break;
        }

        if (QFile::exists(spawned) || app->currentTab != NewProject) {
            fail("New before a project is open did not reuse the window");
        }

        if (!projectBox("comboProjName")->currentText().isEmpty() || !projectBox("comboProjCat")->currentText().isEmpty()) {
            fail("New kept the half-typed project");
        }

        checkStartButton();
        checkForm();
        next();
        break;

    case CloseEmptyForm:
        app->widgets[NewProject]->findChild<QLineEdit *>("editBasePath")->setText(base);
        projectBox("comboProjName")->setEditText("mainwindow");
        closeAndRefuse(false, "");
        next();
        break;

    case CloseTypedForm:
        if (closeAndRefuse(true, "Quit with a typed project did not ask")) {
            next();
        }

        break;

    case StayInForm:
        if (app->currentTab != NewProject || QFile::exists(spawned) || projectBox("comboProjName")->currentText() != "mainwindow") {
            fail("Cancel did not keep the form, or New started a second program");
        }

        urlBox()->setPlainText("http://127.0.0.1:1/");

        if (!app->settleProject() || app->currentTab != Options) {
            fail("the form refused the project");
        }

        app->newProjAct->trigger();
        next();
        break;

    case NewAfterProject:
        if (QFile::exists(spawned)) {
            if (app->currentTab != Options) {
                fail("New after a project was chosen left the form");
            }

            app->restartWizard();
            QTimer::singleShot(0, app, &QWidget::close);
            step = Quitting;
            sinceStep.restart();
        } else if (sinceStep.elapsed() >= 10000) {
            fail("New after a project was chosen did not start a second program");
        }

        break;

    case Quitting:
        if (question() != nullptr) {
            fail("Quit on the list asked");
        }

        break;

    default:
        break;
    }
}

void checkWindow()
{
#ifdef Q_OS_MACOS
    if (!app->modifyOptAct->shortcut().isEmpty()) {
        fail("Modify options takes Cmd+M from Minimize");
    }
#else
    if (app->modifyOptAct->shortcut() != QKeySequence(Qt::CTRL | Qt::Key_M)) {
        fail("Modify options has no Ctrl+M");
    }
#endif

    if (app->loadDefOptAct->shortcut() != QKeySequence(Qt::CTRL | Qt::Key_L)) {
        fail("Load default options has no Ctrl+L");
    }

    if (!app->findChildren<QToolBar *>().isEmpty()) {
        fail("the window has a toolbar");
    }

    for (int size : {16, 20, 24, 32, 48, 64, 128, 256}) {
        if (!app->windowIcon().availableSizes().contains(QSize(size, size))) {
            fail("the window icon misses one of its sizes");
        }
    }
}
}

int main(int argc, char **argv)
{
    QStandardPaths::setTestModeEnabled(true); // a run outside ctest must not touch the real settings
    const QByteArray child = qgetenv("MAINWINDOW_TEST_SPAWNED");

    // File > New starts this same program, which only reports that it ran.
    if (!child.isEmpty()) {
        QFile f(QString::fromLocal8Bit(child));
        return f.open(QIODevice::WriteOnly) ? 0 : 1;
    }

    QApplication qapp(argc, argv);
    const bool closeOnStart = argc > 1 && QByteArray(argv[1]) == "start";
    const QString base = testDir() + "/mainwindow-base" + (closeOnStart ? "-start" : "");
    QDir(base).removeRecursively();
    QDir().mkpath(base);
    spawned = base + "/spawned";
    qputenv("MAINWINDOW_TEST_SPAWNED", QFile::encodeName(spawned));

    app = new HTTraQt(0, Qt::Window);
    app->show();
    checkWindow();
    sinceStep.start();
    QTimer timer;

    if (closeOnStart) {
        step = Quitting; // the same check: the app must quit and never ask
        QTimer::singleShot(0, app, &QWidget::close);
        QObject::connect(&timer, &QTimer::timeout, &timer, [] {
            if (question() != nullptr) {
                fail("Quit on the list asked");
            }

            if (sinceStep.elapsed() > 10000) {
                fail("Quit on the list did not quit");
            }
        });
    } else {
        QObject::connect(&timer, &QTimer::timeout, &timer, [base] {
            tick(base);
        });
    }

    timer.start(100);
    qapp.exec();

    if (step != Quitting) {
        fail("the app quit too early");
    }

    std::printf("mainwindow: all checks passed\n");
    std::fflush(stdout);
    std::_Exit(0); // the main window is not torn down
}
