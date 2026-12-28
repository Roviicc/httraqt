// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Xavier Roche

// With a 20 pt desktop font, the windows must follow it, show each text widget at its full size and fit a 1366x768 screen.

#include <cstdio>
#include <QAbstractButton>
#include <QApplication>
#include <QComboBox>
#include <QDir>
#include <QFontInfo>
#include <QFontMetrics>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QRegularExpression>
#include <QScreen>
#include <QScrollArea>
#include <QScrollBar>
#include <QSettings>
#include <QStandardPaths>
#include <QTabBar>
#include <QTimer>
#include <functional>
#include "httraqt.h"
#include "usersettings.h"
#include "AboutDialog.h"
#include "AcceptDialog.h"
#include "BuildStringDialog.h"
#include "InsertUrlDialog.h"
#include "LinkDialog.h"
#include "LogDialog.h"
#include "MirrorHead.h"
#include "OptionsDialog.h"
#include "ProgressTab.h"
#include "TransferDialog.h"
#ifdef HTTRAQT_LOGIN_BROWSER_BUILT
#include "browserlogin.h"
#endif
#include "buttonPanel.h"
#include "uikit.h"

static const int pt = 20;
static const QSize screenSize(1366, 768);
static int failures = 0;
static int sized = 0;

static void expect(bool ok, const QString &what, const QString &detail = QString())
{
    if (!ok) {
        std::printf("FAIL: %s: %s\n", qPrintable(what), qPrintable(detail));
        failures++;
    }
}

static QString sizeText(const QSize &s)
{
    return QString("%1x%2").arg(s.width()).arg(s.height());
}

static void settle()
{
    for (int i = 0; i < 3; i++) {
        QCoreApplication::sendPostedEvents();
        QApplication::processEvents();
    }
}

// Is each shown text widget of @p top as large as its text needs, in a text style that follows the application font?
static void checkShown(QWidget *top, const QString &where)
{
    settle();
    const int want = QFontInfo(QApplication::font()).pixelSize();
    const QList<QWidget *> all = top->findChildren<QWidget *>();

    for (QWidget *w : all) {
        const QString what = where + "/" + w->objectName();
        // The text styles go from 11 to 22 units, where 13 is the body text.
        expect(QFontInfo(w->font()).pixelSize() >= want * 0.8 && QFontInfo(w->font()).pixelSize() <= want * 1.75, what + " font", QString::number(QFontInfo(w->font()).pixelSize()) + " px of " + QString::number(want));

        if (!w->isVisibleTo(top) || w->objectName().startsWith("qt_")) {
            continue;
        }

        QLabel *label = qobject_cast<QLabel *>(w);
        QAbstractButton *button = qobject_cast<QAbstractButton *>(w);
        const bool field = qobject_cast<QComboBox *>(w) != nullptr || qobject_cast<QLineEdit *>(w) != nullptr;

        // An editable combo box sizes its own line edit.
        if (qobject_cast<QComboBox *>(w->parentWidget()) != nullptr) {
            continue;
        }

        if ((!button && !label && !field) || (label && label->text().isEmpty()) || (button && button->text().isEmpty())) {
            continue;
        }

        sized++;
        const QSize got = w->size();
        const QSize hint = w->sizeHint();

        if (qobject_cast<ElidedLabel *>(w) != nullptr) { // it shortens its text and has a tip with all of it
            expect(got.height() >= label->fontMetrics().height(), what + " height", sizeText(got));
            continue;
        }

        if (label && label->wordWrap()) {
            expect(got.height() >= label->heightForWidth(got.width()), what + " height",
                   sizeText(got) + " < " + QString::number(label->heightForWidth(got.width())));

            // Wrapping may break between words, never inside one.
            if (label->textFormat() == Qt::PlainText || !Qt::mightBeRichText(label->text())) {
                for (const QString &word : label->text().split(QRegularExpression("\\s+"), Qt::SkipEmptyParts)) {
                    const int need = label->fontMetrics().horizontalAdvance(word) + 2 * label->margin();
                    expect(label->contentsRect().width() >= need, what + " word", word + " in " + sizeText(got));
                }
            }

            continue;
        }

        expect(got.height() >= hint.height(), what + " height", sizeText(got) + " < hint " + sizeText(hint));

        // A text field may be narrower than its hint, and scrolls its text.
        QComboBox *combo = qobject_cast<QComboBox *>(w);

        if (qobject_cast<QLineEdit *>(w) == nullptr && (combo == nullptr || !combo->isEditable())) {
            expect(got.width() >= hint.width(), what + " width", sizeText(got) + " < hint " + sizeText(hint));
        }
    }
}

// Does the window @p top lie on the screen, frame included?
static void checkFits(QWidget *top, const QString &where)
{
    const QRect avail = top->screen()->availableGeometry();
    const QRect frame = top->frameGeometry();
    expect(avail.contains(frame), where + " window", QString("frame %1 at %2,%3").arg(sizeText(frame.size())).arg(frame.x()).arg(frame.y()));
    const QSize min = top->minimumSizeHint().expandedTo(top->minimumSize());
    expect(min.width() <= avail.width() && min.height() <= avail.height(), where + " minimum", sizeText(min));
}

// Does @p area scroll only in a direction where its window already fills the screen?
static void checkScroll(QScrollArea *area, const QString &where)
{
    settle();
    const QSize frame = area->window()->frameGeometry().size();
    const QSize avail = area->screen()->availableGeometry().size();
    const QString detail = QString("%1 in %2, window %3").arg(sizeText(area->widget()->size()), sizeText(area->viewport()->size()),
                           sizeText(frame));
    expect(!area->verticalScrollBar()->isVisible() || frame.height() >= avail.height(), where + " scrolls down", detail);
    expect(!area->horizontalScrollBar()->isVisible() || frame.width() >= avail.width(), where + " scrolls across", detail);
}

static void checkNoScroll(QScrollArea *area, const QString &where)
{
    settle();
    expect(!area->verticalScrollBar()->isVisible() && !area->horizontalScrollBar()->isVisible(), where + " scrolls",
           QString("%1 in %2").arg(sizeText(area->widget()->size()), sizeText(area->viewport()->size())));
}

// Shows @p dialog, opened at the screen's corner when it is one that @p moves back onto the screen.
static void checkDialog(QWidget *dialog, const QString &where, bool moves = false)
{
    if (moves) {
        dialog->move(dialog->screen()->availableGeometry().bottomRight() - QPoint(50, 50));
    }

    dialog->show();
    checkShown(dialog, where);
    checkFits(dialog, where);
}

static void checkModal(const QString &where)
{
    QTimer::singleShot(0, qApp, [where]() {
        QWidget *box = QApplication::activeModalWidget();
        expect(box != nullptr, where, "not shown");

        if (box != nullptr) {
            checkShown(box, where);
            checkFits(box, where);
            box->close();
        }
    });
}

// Does Build String show its help unwrapped, and the example path whole when the screen has room?
static void checkBuildString(BuildStringDialog *build, const QString &where)
{
    QLabel plain(build->label->text());
    plain.setFont(build->label->font());
    expect(build->label->width() >= plain.sizeHint().width(), where + " help wraps", sizeText(build->label->size()));
    QLabel whole(build->translate(_Q3));
    whole.setFont(build->label_2->font());
    const int width = whole.sizeHint().width();
    const int screen = build->screen()->availableGeometry().width();
    expect(width > screen * 3 / 4 || build->label_2->text() == whole.text(), where + " path cut", build->label_2->text());
    expect(width <= screen || build->label_2->text().contains(QChar(0x2026)), where + " path not cut", build->label_2->text());
    // The file name at the end is what the example shows.
    expect(build->label_2->text().endsWith(".gif"), where + " file name", build->label_2->text());
}

// Checks Build String with the home folder @p home, when the language's example shows it.
static void withHome(HTTraQt *app, const QString &home, const QString &where, const std::function<void(BuildStringDialog *)> &more)
{
    const QByteArray saved = qgetenv("HOME");
    const QByteArray profile = qgetenv("USERPROFILE");
    qputenv("HOME", home.toLocal8Bit());
    qputenv("USERPROFILE", home.toLocal8Bit());
    // The catalogs put the home folder in their texts when they load.
    app->getLangTable();

    if (app->translate(_Q3).contains(home)) {
        BuildStringDialog build(app, QString());
        build.show();
        checkBuildString(&build, where);
        checkFits(&build, where);
        checkNoScroll(build.findChild<QScrollArea *>("label_2Scroll"), where);
        more(&build);
    }

    qputenv("HOME", saved);
    qputenv("USERPROFILE", profile);
    app->getLangTable();
}

// Shows page @p page of the window as the mirror would, without starting one.
static void showPage(HTTraQt *app, int page)
{
    app->activatePage(0);

    if (page == 1 || page == 5) {
        app->activatePage(page);
    } else if (page == 4) {
        app->currentTab = 4;
        app->showRunning();
    }

    settle();
}

static void setPointSize(int size)
{
    QFont font = QApplication::font();
    font.setPointSize(size);
    QApplication::setFont(font);
}

int main(int argc, char *argv[])
{
    QStandardPaths::setTestModeEnabled(true); // a run outside ctest must not touch the real settings
    QApplication qapp(argc, argv);

    if (QApplication::primaryScreen()->availableGeometry().size() != screenSize) {
        std::printf("FAIL: the screen is %s, not %s\n", qPrintable(sizeText(QApplication::primaryScreen()->availableGeometry().size())),
                    qPrintable(sizeText(screenSize)));
        return 1;
    }

    // Another language, such as Deutsch, has longer texts.
    const QString language = argc > 1 ? QString::fromLocal8Bit(argv[1]) : QString("English");
    userSettings().setValue("LANGUAGE", language);

    setPointSize(pt);
    // The font in use explains a failure on another platform.
    const QFontInfo info(QApplication::font());
    std::printf("font: %s, %d px, \"Action:\" is %d px wide\n", qPrintable(info.family()), info.pixelSize(),
                QFontMetrics(QApplication::font()).horizontalAdvance("Action:"));
    HTTraQt *app = new HTTraQt(0, Qt::Window);
    // As main() does, so the Log in button shows.
    app->pickDefaultLoginBackend();
    app->setLangGUI();

    if (app->currentLang != language || (language != "English" && app->translate(_CLOSE) == "Close")) {
        std::printf("FAIL: the %s catalog is not loaded, the language is %s\n", qPrintable(language), qPrintable(app->currentLang));
        return 1;
    }

    app->show();
    settle();

    for (int i : {0, 1, 4, 5}) {
        const QString where = QString("page%1").arg(i);
        showPage(app, i);
        checkShown(app, where);
        checkFits(app, where);
    }

    // The form scrolls, and its buttons stay in view.
    showPage(app, 1);
    expect(!app->pagesScroll->horizontalScrollBar()->isVisible(), "form scrolls across", sizeText(app->pagesScroll->widget()->size()));

    for (QWidget *b : {app->buttonsWidget->stopButton, app->buttonsWidget->saveButton, app->buttonsWidget->nextButton}) {
        expect(app->rect().contains(QRect(b->mapTo(app, QPoint(0, 0)), b->size())), "form button in view", b->objectName());
    }

    // Long numbers do not push the running page past the screen.
    showPage(app, 4);
    ProgressTab *progress = static_cast<ProgressTab *>(app->widgets[4]);

    for (int i = 0; i < MirrorHead::StatCount; i++) {
        progress->head->setStat(MirrorHead::Stat(i), "123456789 / 123456789");
    }

    settle();
    checkFits(app, "long numbers");

    app->initOptions();
    {
        OptionsDialog dialog(app);
        dialog.show();
        settle();
        QScrollArea *area = dialog.findChild<QScrollArea *>("pageScroll");
        QTabBar *tabs = dialog.findChild<QTabBar *>("tabBar");

        for (int i = 0; i < tabs->count(); i++) {
            const QString where = "options " + tabs->tabText(i);
            tabs->setCurrentIndex(i);
            checkShown(&dialog, where);
            checkFits(&dialog, where);
            expect(!area->horizontalScrollBar()->isVisible(), where + " scrolls across", sizeText(area->widget()->size()));
        }
    }

    {
        AboutDialog about(app);
        about.show();
        checkShown(&about, "about");
        checkFits(&about, "about");
        checkScroll(about.findChild<QScrollArea *>("labelScroll"), "about");
        InsertUrlDialog url(app);
        checkDialog(&url, "inserturl", true);
        BuildStringDialog build(app, QString());
        build.show();
        checkShown(&build, "buildstring");
        checkFits(&build, "buildstring");
        checkNoScroll(build.findChild<QScrollArea *>("label_2Scroll"), "buildstring");
        checkBuildString(&build, "buildstring");
        // A short example must not make the help wrap.
        withHome(app, "/x5h", "short buildstring", [](BuildStringDialog *) {});
        LinkDialog link("a.html", LinkDialog::hostScopes("www.example.com"), app);
        checkDialog(&link, "link", true);
        LogDialog log(QDir::tempPath(), false, app);
        checkDialog(&log, "log");
        TransferDialog transfers([]() {
            return QVector<t_StatsBuffer>();
        }, QString(), app);
        checkDialog(&transfers, "transfers");
        AcceptDialog accept(app, QMap<QString, QString>(), QUrl());
        checkDialog(&accept, "accept", true);
#if defined(HTTRAQT_LOGIN_BROWSER_BUILT) && !defined(Q_OS_MACOS)
        BrowserLoginWindow login(QUrl("about:blank"), "Log in", "Done", "tls", "crash", "Help", QUrl("about:blank"), "Go",
                                 "Clear login", QString(), app);
        checkDialog(&login, "login");
#endif
    }

    checkModal("messagebox");
    MessageBox::exec(app, "Title", "Some text", QMessageBox::Question);

    // At a common desktop size nothing scrolls, and the options keep one size from tab to tab.
    setPointSize(9);

    showPage(app, 1);
    checkNoScroll(app->pagesScroll, "9 pt form");

    {
        // A window that is large enough keeps its designed size.
        InsertUrlDialog url(app);
        const QSize designed = url.size().expandedTo(url.minimumSizeHint());
        url.show();
        settle();
        expect(url.size() == designed, "9 pt inserturl size", sizeText(url.size()) + " != " + sizeText(designed));
    }

    {
        AboutDialog about(app);
        about.show();
        settle();
        expect(about.label_2->width() >= about.label_2->sizeHint().width(), "9 pt about logo", sizeText(about.label_2->size()));
        BuildStringDialog build(app, QString());
        build.show();
        checkBuildString(&build, "9 pt buildstring");
        checkFits(&build, "9 pt buildstring");
    }

    {
        // A home path wider than the screen is cut in its middle.
        const QString deep = QDir::tempPath() + "/" + QString("deep/").repeated(100) + "home";
        withHome(app, deep, "9 pt deep buildstring", [deep](BuildStringDialog *build) {
            expect(build->label_2->text().contains(deep.left(deep.indexOf("deep") + 5)), "9 pt deep buildstring start", build->label_2->text());
            expect(!build->label_2->text().contains(deep), "9 pt deep buildstring elided", build->label_2->text());
        });
    }

    {
        QSettings s = userSettings();
        s.remove("sizeSettings");
        s.remove("posSettings");
    }

    {
        OptionsDialog dialog(app);
        dialog.show();
        settle();
        QScrollArea *area = dialog.findChild<QScrollArea *>("pageScroll");
        QTabBar *tabs = dialog.findChild<QTabBar *>("tabBar");
        const QSize start = dialog.size();

        for (int i = 0; i < tabs->count(); i++) {
            const QString where = "9 pt options " + tabs->tabText(i);
            tabs->setCurrentIndex(i);
            settle();
            expect(!area->horizontalScrollBar()->isVisible(), where + " scrolls across", sizeText(area->widget()->size()));
            checkFits(&dialog, where);
            expect(dialog.size() == start, where + " size", sizeText(dialog.size()) + " != " + sizeText(start));
        }
    }

    expect(sized > 200, "widgets checked", QString::number(sized));

    if (failures == 0) {
        std::printf("PASS\n");
    }

    delete app;
    return failures == 0 ? 0 : 1;
}
