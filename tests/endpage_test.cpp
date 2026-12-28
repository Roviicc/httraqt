// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Xavier Roche

// The result page: Browse says so when the mirror has no index.html, each ending has its own title, reason and button,
// the numbers are the final ones, and the log pages come along in the user's language.

#include <cstdio>
#include <cstdlib>
#include <functional>
#include <string>
#include <QAbstractButton>
#include <QAction>
#include <QActionGroup>
#include <QApplication>
#include <QComboBox>
#include <QDesktopServices>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QScrollBar>
#include <QStandardPaths>
#include <QTabWidget>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTemporaryDir>
#include <QTextBrowser>
#include <QTextEdit>
#include <QThread>
#include <QTimer>
#include <QUrl>
#include "httraqt.h"
#include "buttonPanel.h"
#include "FinalTab.h"
#include "MirrorHead.h"
#include "NewProjTab.h"
#include "OptionsTab.h"
#include "ProgressTab.h"
#include "check.h"
#include "uikit.h"

namespace
{
enum Page { Start, NewProject, Options, Confirm, Progress, Final }; // order of HTTraQt::widgets

void write(const QString &name, const char *text)
{
    QFile f(name);
    expect(f.open(QIODevice::WriteOnly) && f.write(text) > 0, "the test writes a log");
}

// Runs the event loop until @p done holds or @p ms pass, and returns @p done.
template <typename F> bool waitFor(F done, int ms)
{
    QElapsedTimer elapsed;
    elapsed.start();

    while (!done() && elapsed.elapsed() < ms) {
        QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
        QThread::msleep(5);
    }

    return done();
}

// Clicks @p button and returns the text of the message box it opens, or "" when none opens.
QString clickBox(QPushButton *button)
{
    QString text;
    QObject scope; // cancels the timer before text goes away
    QTimer::singleShot(0, &scope, [&text] {
        if (QMessageBox *box = qobject_cast<QMessageBox *>(QApplication::activeModalWidget())) {
            text = box->text();
            box->button(QMessageBox::Yes)->click();
        }
    });
    button->click();
    QCoreApplication::processEvents();
    return text;
}

// Runs a mirror of @p url as project @p name through the form until the result page shows, calling @p beforeStart just before the start.
void mirror(HTTraQt &app, const QString &base, const QString &name, const QString &url, const std::function<void()> &beforeStart = nullptr)
{
    app.restartWizard();
    app.newProjAct->trigger();
    app.newProjTab()->editBasePath->setText(base);
    app.newProjTab()->comboProjName->setEditText(name);
    app.optionsTab()->textEdit->setPlainText(url);
    expect(app.settleProject(), "the form takes the project");

    if (beforeStart) {
        beforeStart();
    }

    QTimer::singleShot(0, app.buttonsWidget->nextButton, &QAbstractButton::click);

    if (!waitFor([&app] { return app.currentTab == Final; }, 60000)) {
        std::printf("FAIL: the mirror %s did not reach the result page\n", qPrintable(name));
        std::fflush(stdout);
        std::_Exit(1);
    }
}

// Returns the names of the buttons that the note at the top offers.
QStringList offered(const FinalTab *end)
{
    QStringList names;

    for (const QPushButton *b : {end->label4, end->continueButton, end->limitsButton, end->againButton}) {
        if (!b->isHidden()) {
            names << b->objectName();
        }
    }

    return names;
}
}

int main(int argc, char **argv)
{
    QStandardPaths::setTestModeEnabled(true); // a run outside ctest must not touch the real settings
    QApplication qapp(argc, argv);
    QTemporaryDir tmp;
    QDir(tmp.path()).mkdir("p");
    write(tmp.path() + "/p/hts-log.txt", "12:00:00\tInfo: \tok\n");
    write(tmp.path() + "/p/hts-err.txt", "12:00:00\tError: \tbad\n");

    HTTraQt app(0, Qt::Window);
    app.show();
    app.currentWorkDir = tmp.path();
    app.currentProject = "p";
    FinalTab *end = static_cast<FinalTab *>(app.widgets[Final]);
    // Stands in for the browser, so the test sees what Browse opens.
    QTextBrowser opened;
    QDesktopServices::setUrlHandler("file", &opened, "setSource");
    QPushButton *browse = end->label4;
    const QString missing = clickBox(browse);
    expect(missing.contains("index.html") && missing.contains(QDir::toNativeSeparators(tmp.path() + "/p")),
           "Browse says the mirror has no index.html");
    expect(opened.source().isEmpty(), "Browse opens nothing when index.html is missing");
    write(tmp.path() + "/p/index.html", "<html></html>");
    expect(clickBox(browse).isEmpty(), "Browse shows no message when index.html exists");
    expect(opened.source() == QUrl::fromLocalFile(tmp.path() + "/p/index.html"), "Browse opens index.html");
    QDesktopServices::unsetUrlHandler("file");

    // The engine counts the 404 just before the mirror ends, so the result page must read the final count.
    QTcpServer server;
    expect(server.listen(QHostAddress::LocalHost), "the test server listens");
    QObject::connect(&server, &QTcpServer::newConnection, &server, [&server] {
        while (QTcpSocket *s = server.nextPendingConnection()) {
            QObject::connect(s, &QTcpSocket::readyRead, s, [s] {
                if (s->peek(s->bytesAvailable()).contains("\r\n\r\n")) {
                    s->readAll();
                    s->write("HTTP/1.0 404 Not Found\r\nContent-Length: 0\r\n\r\n");
                    s->disconnectFromHost();
                }
            });
        }
    });
    mirror(app, tmp.path(), "endpage", QString("http://127.0.0.1:%1/").arg(server.serverPort()));
    expect(app.SInfo.stat_errors > 0, "the engine counted the missing page");
    expect(end->head->statValue(MirrorHead::Errors)->text() == QString::number(app.SInfo.stat_errors), "the result shows the final error count");
    QLabel *text = end->label1176;
    const auto title = [end] {
        return end->head->banner->titleLabel()->text();
    };

    ProgressTab *progress = static_cast<ProgressTab *>(app.widgets[Progress]);
    QScrollBar *across = progress->logView->horizontalScrollBar();
    expect(across->value() == 0, "the end page shows the start of each log line");
    end->hide();
    app.engineLog.addLine(LOG_ERROR, std::string(400, 'x').c_str());
    progress->showLog();
    end->show();
    QApplication::processEvents();
    expect(across->maximum() > 0 && across->value() == 0, "a log filled while hidden shows the start of each line");

    write(tmp.path() + "/page.html", "<html>ok</html>");
    mirror(app, tmp.path(), "clean", QUrl::fromLocalFile(tmp.path() + "/page.html").toString());
    expect(end->lastEnd() == MirrorEnd::Complete && title() == "Mirroring operation complete." && text->text().contains(QDir::toNativeSeparators(tmp.path() + "/clean")),
           "a complete mirror does not say where the copy is");
    expect(offered(end) == QStringList{"label4"}, "a complete mirror does not offer to browse it");
    expect(end->head->statValue(MirrorHead::Written)->text() != "0" && end->head->statValue(MirrorHead::Bytes)->text() != "0 B",
           "a complete mirror does not keep its size");

    // A folder in the way of the WARC archive makes the engine fail the mirror and say why.
    mirror(app, tmp.path(), "failed", QUrl::fromLocalFile(tmp.path() + "/page.html").toString(), [&app, &tmp] {
        app.SetProfile("Warc", 1);
        app.SetProfile("WarcFile", QString("a.warc"));
        QDir().mkpath(tmp.path() + "/failed/a.warc");
    });
    expect(end->lastEnd() == MirrorEnd::Failed, "a mirror that lost its WARC archive reads as failed");
    const QString failedTitle = cTranslator::translate(_MIRROR_FAILED).section('\n', 0, 0);
    expect(title() == failedTitle && text->text() == "The WARC archive could not be written completely.",
           "the failed mirror does not explain the lost WARC archive with the warc_lost text");
    expect(offered(end) == QStringList{"againButton"}, "a failed mirror does not offer to try again");

    // The engine refuses this pair before the run, so it gives a message but no reason.
    mirror(app, tmp.path(), "refusedopt", QUrl::fromLocalFile(tmp.path() + "/page.html").toString() + " --clean-urls -%M");
    expect(end->lastEnd() == MirrorEnd::Failed, "a mirror the engine refused does not read as failed");
    expect(text->text().startsWith("\"--clean-urls cannot be used with -%M"), "a mirror the engine refused does not quote its message");

    const QString dns = cTranslator::translate(_REASON_DNS);
    const QString rolledBackText = cTranslator::translate(_MIRROR_ROLLED_BACK);
    mirror(app, tmp.path(), "dns", "http://no-such-host.invalid/");
    expect(end->lastEnd() == MirrorEnd::RolledBack, "a mirror of an unknown host reads as rolled back");
    expect(text->text() == dns && dns.contains("name could not be found"), "a mirror of an unknown host does not say the name was not found");
    expect(title() == "Nothing new was downloaded, so no files were changed.", "a first mirror that got nothing claims a restore");

    // Nothing listens on port 1.
    mirror(app, tmp.path(), "refused", "http://127.0.0.1:1/");
    expect(text->text() == "Could not connect to the server. Check the address and your network.", "a mirror of a refused port does not say it could not connect");
    expect(progress->failedSheet->rowCount() == 1 && progress->failedSheet->item(0, 0)->text().contains("127.0.0.1:1/")
           && end->logTabs->currentWidget() == progress->tabFailed, "a mirror of a refused port does not list its one failed link");

    // The note counts the failed links, which the page below lists.
    app.SInfo.stat_errors = 0;
    app.engineLog.resetFailedSummary();
    app.engineLog.addFailedLink("h", "/1", "Not Found");
    end->showEndState(MirrorEnd::Complete);
    const QString one = text->text();
    app.engineLog.addFailedLink("h", "/2", "Not Found");
    end->showEndState(MirrorEnd::Complete);
    expect(one == cTranslator::translate(_UI_ONE_LINK_FAILED) && text->text() == cTranslator::translate(_UI_SOME_LINKS_FAILED).arg(2),
           "the note does not count the failed links");
    app.engineLog.resetFailedSummary();

    end->showEndState(MirrorEnd::Failed, "<b>x</b>");
    expect(title() == failedTitle && text->text() == "\"<b>x</b>\"", "a failed mirror does not quote its message once, verbatim");
    expect(text->textFormat() == Qt::PlainText, "the end text is not shown as plain text");

    end->showEndState(MirrorEnd::Failed);
    expect(title() == failedTitle && !text->text().contains('"'), "a failed mirror with no message quotes one");

    end->showEndState(MirrorEnd::Failed, "engine says", "dns");
    expect(text->text() == dns, "a known reason does not replace the engine's message");

    end->showEndState(MirrorEnd::Failed, "engine says", "from_a_newer_engine");
    expect(text->text() == "\"engine says\"", "an unknown reason does not fall back to the engine's message");

    end->showEndState(MirrorEnd::RolledBack, "engine says", "dns");
    expect(title() == rolledBackText.section('\n', 0, 0) && text->text() == dns, "a rolled-back mirror does not explain a known reason");

    end->showEndState(MirrorEnd::RolledBack, "engine says", "from_a_newer_engine");
    expect(!text->text().contains("engine says"), "a rolled-back mirror quotes the engine's message");

    end->showEndState(MirrorEnd::Failed, QString(), "run_write");
    expect(text->text().endsWith("hts-run.json could not be written."), "a write reason does not name its file");

    end->showEndState(MirrorEnd::Failed, QString(), "cache_write");
    expect(text->text().endsWith("hts-cache folder could not be written."), "a cache write reason does not name the hts-cache folder");

    end->showEndState(MirrorEnd::Stopped);
    expect(offered(end) == QStringList{"continueButton"}, "a stopped mirror does not offer to continue");
    end->showEndState(MirrorEnd::Capped);
    expect(offered(end) == QStringList{"limitsButton"}, "a mirror that reached a limit does not offer to change it");

    for (MirrorEnd state : {MirrorEnd::Complete, MirrorEnd::Capped, MirrorEnd::Stopped}) {
        end->showEndState(state, "stale", "dns");
        expect(!text->text().contains("stale") && !text->text().contains(dns), "a mirror that did not fail gives a reason");
    }

    // The texts come from the engine catalog, so another language shows its own.
    end->showEndState(MirrorEnd::Complete);
    // Switching language is saved, so switch back or the next test starts in French.
    auto pickLanguage = [&app](const QString & name) {
        for (QActionGroup *group : app.findChildren<QActionGroup *>()) {
            for (QAction *a : group->actions()) {
                if (a->data().toString() == name) {
                    a->trigger();
                    return true;
                }
            }
        }

        return false;
    };
    const QString startLang = app.currentLang;
    const bool picked = pickLanguage("Francais");
    expect(picked && title() == QString::fromUtf8("La copie du site est terminée"), "the French result page does not have a French title");

    // The end page borrows the log tabs, and a new mirror carries their titles back.
    const QStringList frenchTabs = {QString::fromUtf8("Fichier journal"), QString::fromUtf8("Liens en échec")};
    auto tabTitles = [](QTabWidget * tabs) {
        QStringList titles;

        for (int i = 0; i < tabs->count(); i++) {
            titles << tabs->tabText(i);
        }

        return titles;
    };
    expect(tabTitles(end->logTabs) == frenchTabs, "the end page's log tabs keep their old language");
    progress->moveLogPages(end->logTabs, progress->tabWidget);
    expect(tabTitles(progress->tabWidget).mid(1) == frenchTabs, "the progress page's log tabs keep their old language");
    expect(pickLanguage(startLang), "the test cannot switch back to its first language");

    if (failures == 0) {
        std::printf("endpage: all checks passed\n");
    }

    return exitCode();
}
