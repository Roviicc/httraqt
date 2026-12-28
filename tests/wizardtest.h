// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Xavier Roche

// Drives the main window from the list of mirrors through the New project form, against a local server.

#ifndef WIZARDTEST_H
#define WIZARDTEST_H

#include <cstdio>
#include <cstdlib>
#include <QAbstractButton>
#include <QApplication>
#include <QStandardPaths>
#include <QComboBox>
#include <QDir>
#include <QElapsedTimer>
#include <QLineEdit>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTextEdit>
#include <QTimer>
#include "httraqt.h"
#include "buttonPanel.h"
#include "menuitems.h"
#include "MirrorsPage.h"
#include "testdir.h"

namespace wizard
{
enum Page { Start, NewProject, Options, Confirm, Progress, Final }; // order of HTTraQt::widgets
enum Step { ClickNew, NameProject, SetUrl, MirrorStarted }; // a test's own steps start at MirrorStarted

inline HTTraQt *app;
inline int step = ClickNew;
inline QElapsedTimer sinceStep;

[[noreturn]] inline void fail(const char *why)
{
    std::printf("FAIL: step %d: %s\n", step, why);
    std::fflush(nullptr);
    std::_Exit(1);
}

inline void next()
{
    step++;
    sinceStep.restart();
}

inline void click(QAbstractButton *button)
{
    if (!button->isEnabled()) {
        fail(qPrintable("the button \"" + button->text() + "\" is disabled"));
    }

    QTimer::singleShot(0, button, &QAbstractButton::click);
}

/// Presses New project on the list.
inline void clickNew()
{
    click(app->mirrorsPage()->newButton);
}

/// Presses Start mirror in the form.
inline void clickStart()
{
    click(app->buttonsWidget->nextButton);
}

/// Names the project in the form, then does what opening the options does: it looks the project up.
inline void nameProject(const QString &base, const QString &project)
{
    app->widgets[NewProject]->findChild<QLineEdit *>("editBasePath")->setText(base);
    app->widgets[NewProject]->findChild<QComboBox *>("comboProjName")->setEditText(project);

    if (!app->settleProject()) {
        fail("the form refused the project");
    }
}

/// Runs the steps up to MirrorStarted; @p setup tunes the Options and Confirm parts of the form before the start.
inline void fillWizard(const QString &url, const QString &base, const char *project, void (*setup)(Page))
{
    if (sinceStep.elapsed() > 60000) {
        fail("timed out");
    }

    if (step == ClickNew) {
        clickNew();
        next();
    } else if (step == NameProject && app->currentTab == NewProject) {
        nameProject(base, project);
        next();
    } else if (step == SetUrl && app->currentTab == Options) {
        app->widgets[Options]->findChild<QTextEdit *>("textEdit")->setText(url);
        setup(Options);
        setup(Confirm);
        clickStart();
        next();
        // Queued before the mirror can end, so it sees the progress page the click opened.
        QTimer::singleShot(0, app, [] {
            if (app->currentTab == Progress && !wrongMenuItems(app, Progress).isEmpty()) {
                fail(qPrintable("the progress page sets these items wrong:" + wrongMenuItems(app, Progress)));
            }
        });
    }
}

/// Answers each request with the HTML page @p serve returns for its path, calls @p tick every 100 ms
/// until it exits the event loop, then exits with what @p finish returns for the base folder.
[[noreturn]] inline void run(int argc, char **argv, const char *project, QByteArray (*serve)(const QByteArray &path),
                             void (*tick)(const QString &url, const QString &base), int (*finish)(const QString &base))
{
    QStandardPaths::setTestModeEnabled(true); // a run outside ctest must not touch the real settings
    QApplication qapp(argc, argv);
    QTcpServer server;

    if (!server.listen(QHostAddress::LocalHost)) {
        fail("cannot listen");
    }

    QObject::connect(&server, &QTcpServer::newConnection, &server, [&server, serve] {
        while (QTcpSocket *s = server.nextPendingConnection()) {
            QObject::connect(s, &QTcpSocket::readyRead, s, [s, serve] {
                const QByteArray req = s->peek(s->bytesAvailable());

                if (!req.contains("\r\n\r\n")) {
                    return;
                }

                s->readAll();
                const QByteArray body = serve(req.split(' ').value(1));
                s->write("HTTP/1.0 200 OK\r\nContent-Type: text/html\r\nContent-Length: "
                         + QByteArray::number(body.size()) + "\r\n\r\n" + body);
                s->disconnectFromHost();
            });
        }
    });
    const QString url = QString("http://127.0.0.1:%1/").arg(server.serverPort());
    const QString base = testDir() + "/" + project + "-base";
    QDir(base).removeRecursively();
    app = new HTTraQt(0, Qt::Window);
    app->show();

    sinceStep.start();
    QTimer timer;
    QObject::connect(&timer, &QTimer::timeout, &timer, [url, base, tick] {
        tick(url, base);
    });
    timer.start(100);
    qapp.exec();

    const int failed = finish(base);
    std::printf("%s: %s\n", project, failed ? "FAIL" : "all checks passed");
    std::fflush(nullptr);
    std::_Exit(failed); // the main window is not torn down
}
}

#endif
