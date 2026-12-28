// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Xavier Roche

// Checks the New project form: a renamed project keeps what was typed, Cancel drops it, only Start and Save save the project,
// a saved project shows what it holds before it starts, and each ending gives a fresh form.

#include <tuple>
#include <QFile>
#include <QKeyEvent>
#include <QPushButton>
#include "wizardtest.h"
#include "OptionsDialog.h"
#include "OptionsTab.h"
#include "translator.h"
#include "uikit.h"

using namespace wizard;

namespace
{
enum OwnStep {
    WriteOld, TypeAbandoned, AbandonedOptionsOk, CheckAbandoned, RenameNew, EditOld, OldOptionsOk, CheckOldCancelled,
    StartOld, SaveOld, CheckSaved, TypeThenOld, LeaveOld, SaveCopy, CheckCopy, Done
};

const QString abandonedUrl = "http://127.0.0.1:1/abandoned";
const QString savedUrl = "http://127.0.0.1:1/saved";
const QString renamedUrl = "http://127.0.0.1:1/renamed";
const QString copiedUrl = "http://127.0.0.1:1/copied";
const QByteArray oldProfile = "Category=Old\nCurrentAction=1\nNear=1\n";
QString base;
QByteArray oldBefore;

QComboBox *projectName()
{
    return app->widgets[NewProject]->findChild<QComboBox *>("comboProjName");
}

QTextEdit *urlBox()
{
    return app->widgets[Options]->findChild<QTextEdit *>("textEdit");
}

QComboBox *action()
{
    return app->widgets[Options]->findChild<QComboBox *>("comboAction");
}

bool saved(const char *project)
{
    return QFile::exists(base + "/" + project + "/hts-cache/winprofile.ini") || QFile::exists(base + "/" + project + ".whtt");
}

QByteArray fileText(const QString &path)
{
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
}

QByteArray profileText(const char *project)
{
    return fileText(base + "/" + project + "/hts-cache/winprofile.ini");
}

QByteArray oldProfileText()
{
    return profileText("old");
}

int nearStart()
{
    int n = -1;
    app->GetProfile("Near", n);
    return n;
}

/// Fails unless the window is back on the list with an empty form.
void checkFresh(const char *why)
{
    if (app->currentTab != Start || app->formOverlay->isVisible() || nearStart() != 0 || app->projectChosen || !urlBox()->toPlainText().isEmpty()
            || !projectName()->currentText().isEmpty() || action()->currentIndex() != 0) {
        fail(why);
    }
}

/// Opens an empty form and names the project in it, as the user does.
void openForm(const QString &project)
{
    app->newProjAct->trigger();

    if (app->currentTab != NewProject) {
        fail("New project did not open the form");
    }

    // Typing hides or shows the hint below the name, which must not move the fields.
    const auto nameTop = [] {
        for (int i = 0; i < 5; i++) { // a layout asks its parents one after the other
            QCoreApplication::sendPostedEvents(nullptr, QEvent::LayoutRequest);
        }

        return projectName()->mapTo(app, QPoint()).y();
    };
    const int before = nameTop();
    app->widgets[NewProject]->findChild<QLineEdit *>("editBasePath")->setText(base);
    projectName()->setEditText(project);
    emit projectName()->lineEdit()->textEdited(project);

    if (nameTop() != before) {
        fail("typing the project name moved the fields of the form");
    }
}

/// Opens "Set options..." on the URL page.
void openOptions()
{
    QMetaObject::invokeMethod(app->widgets[Options], "onSetOptions", Qt::QueuedConnection);
}

/// Presses OK in the options dialog once it shows; returns whether it did.
bool pressOptionsOk()
{
    OptionsDialog *dialog = qobject_cast<OptionsDialog *>(QApplication::activeModalWidget());

    if (dialog == nullptr) {
        return false;
    }

    click(dialog->findChild<QPushButton *>("buttonOk"));
    return true;
}

void tick(const QString &, const QString &dir)
{
    base = dir;

    if (sinceStep.elapsed() > 30000) {
        fail("timed out");
    }

    buttonPanel *buttons = app->buttonsWidget;
    OptionsTab *form = app->optionsTab();

    switch (step) {
    case WriteOld: {
        QFile old(base + "/old/hts-cache/winprofile.ini");

        if (!QDir().mkpath(base + "/old/hts-cache") || !old.open(QIODevice::WriteOnly) || old.write(oldProfile) < 0) {
            fail("cannot write the old project");
        }

        old.close();
        next();
        break;
    }

    // What the user types before the options open is kept.
    case TypeAbandoned:
        openForm("abandoned");
        urlBox()->setPlainText(abandonedUrl);
        action()->setCurrentIndex(1);
        openOptions();
        next();
        break;

    case AbandonedOptionsOk:
        if (pressOptionsOk()) {
            next();
        }

        break;

    case CheckAbandoned:
        if (QApplication::activeModalWidget() == nullptr) {
            if (app->currentTab != NewProject || urlBox()->toPlainText().trimmed() != abandonedUrl || action()->currentIndex() != 1) {
                fail("opening the options lost the address or the action");
            }

            if (saved("abandoned")) {
                fail("the project was saved before Start");
            }

            app->SetProfile("Near", 1);
            click(buttons->stopButton);
            next();
        }

        break;

    case RenameNew:
        if (app->currentTab == Start) {
            checkFresh("Cancel kept the form or the options");

            if (saved("abandoned")) {
                fail("Cancel left a saved project");
            }

            openForm("first");

            if (projectName()->findText("old") < 0) {
                fail("the form does not list the old project");
            }

            urlBox()->setPlainText(renamedUrl);

            if (!app->settleProject()) {
                fail("the form refused a new project");
            }

            app->SetProfile("Near", 1);
            projectName()->setEditText("second");

            if (!app->settleProject() || urlBox()->toPlainText().trimmed() != renamedUrl || nearStart() != 1) {
                fail("renaming a new project lost its address or options");
            }

            next();
        }

        break;

    case EditOld:
        app->restartWizard(); // a form with a project would send the new one to another window
        openForm("old");

        if (!app->settleProject() || nearStart() != 1 || action()->currentIndex() != 1 || form->banner->isHidden()) {
            fail("the old project's options and action were not loaded, or no note says so");
        }

        action()->setCurrentIndex(2);
        urlBox()->setPlainText(abandonedUrl);
        openOptions();
        next();
        break;

    case OldOptionsOk:
        if (pressOptionsOk()) {
            next();
        }

        break;

    case CheckOldCancelled:
        if (QApplication::activeModalWidget() == nullptr) {
            app->restartWizard();

            if (oldProfileText() != oldProfile) {
                fail("the options dialog saved the old project before Start");
            }

            next();
        }

        break;

    // A name that turns out to be a saved project first shows what it holds.
    case StartOld:
        openForm("old");
        urlBox()->setPlainText(savedUrl);
        std::ignore = app->startForm();

        if (app->currentTab != Options || form->banner->isHidden() || nearStart() != 1) {
            fail("a saved project started before the user saw its options");
        }

        if (urlBox()->toPlainText().trimmed() != savedUrl || oldProfileText().contains(savedUrl.toUtf8())) {
            fail("the typed address is lost, or was saved before Start");
        }

        next();
        break;

    case SaveOld:
        click(buttons->saveButton);
        next();
        break;

    case CheckSaved:
        if (app->currentTab == Start) {
            if (!oldProfileText().contains(savedUrl.toUtf8()) || !QFile::exists(base + "/old.whtt")) {
                fail("Save did not save the project");
            }

            checkFresh("Save kept the form or the options");

            // A project made after the form was last shown, as a mirror in this window makes one.
            QFile made(base + "/made/hts-cache/winprofile.ini");

            if (!QDir().mkpath(base + "/made/hts-cache") || !made.open(QIODevice::WriteOnly) || made.write("Category=Made\n") < 0) {
                fail("cannot make a project");
            }

            made.close();
            next();
        }

        break;

    // The note appears by itself once the typing pauses.
    case TypeThenOld:
        openForm("");

        if (projectName()->findText("made") < 0) {
            fail("the form does not list a project made since it was last shown");
        }

        QMetaObject::invokeMethod(projectName()->lineEdit(), "clear");

        for (const QChar c : QString("old")) {
            QKeyEvent key(QEvent::KeyPress, 0, Qt::NoModifier, QString(c));
            QCoreApplication::sendEvent(projectName()->lineEdit(), &key);
        }

        next();
        break;

    case LeaveOld:
        if (app->currentTab == Options) {
            if (form->banner->isHidden() || urlBox()->toPlainText().trimmed() != savedUrl) {
                fail("typing a saved project's name did not show what it holds");
            }

            // A new name after a saved project starts from the defaults and an empty form.
            oldBefore = oldProfileText() + fileText(base + "/old.whtt");
            projectName()->setEditText("copied");

            if (!app->settleProject() || !urlBox()->toPlainText().isEmpty() || nearStart() != 0 || action()->currentIndex() != 0
                    || !form->banner->isHidden()) {
                fail("a new name after a saved project kept its address, options, action or note");
            }

            urlBox()->setPlainText(copiedUrl);
            next();
        }

        break;

    case SaveCopy:
        click(buttons->saveButton);
        next();
        break;

    case CheckCopy:
        if (app->currentTab == Start) {
            const QByteArray copied = profileText("copied");

            if (!copied.contains(copiedUrl.toUtf8()) || copied.contains(savedUrl.toUtf8()) || !copied.contains("Near=0")) {
                fail("the new project was not saved with its own address and the default options");
            }

            if (oldProfileText() + fileText(base + "/old.whtt") != oldBefore) {
                fail("saving the new project changed the old one");
            }

            next();
            QCoreApplication::exit(0);
        }

        break;

    default:
        break;
    }
}

QByteArray serve(const QByteArray &)
{
    return QByteArray();
}

int finish(const QString &)
{
    return step != Done;
}
}

int main(int argc, char **argv)
{
    run(argc, argv, "wizardflow", serve, tick, finish);
}
