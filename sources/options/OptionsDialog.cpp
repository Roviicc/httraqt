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

#include <algorithm>
#include <QApplication>
#include <QSettings>
#include <QScreen>
#include <QSignalBlocker>
#include <QTabBar>
#include <QRadioButton>
#include <QAction>
#include <QCheckBox>
#include <QComboBox>
#include <QDialog>
#include <QGroupBox>
#include <QGuiApplication>
#include <QKeySequence>
#include <QLabel>
#include <QLineEdit>
#include <QList>
#include <QMap>
#include <QMargins>
#include <QMessageBox>
#include <QMetaType>
#include <QPlainTextEdit>
#include <QPoint>
#include <QPushButton>
#include <QSize>
#include <QStringList>
#include <QTextEdit>
#include <QHBoxLayout>
#include <QScrollArea>
#include <QScrollBar>
#include <QVBoxLayout>
#include <QTimer>
#include "includes/textlines.h"


#include "../main/includes/httraqt.h"
#include "../main/includes/resourcedirs.h"
#include "../main/includes/usersettings.h"
#include "includes/OptionsDialog.h"
#include "includes/limitfield.h"
#include "../main/includes/SettingsFrame.h"
#include "../main/includes/Sidebar.h"
#include "../main/includes/fitscreen.h"
#include "../main/includes/liveedit.h"


// Returns the text of @p box as the profile saves it, keeping its lines with CRLF as WinHTTrack does.
static QString savedText(const QTextEdit *box)
{
    QStringList lines;

    for (const QString &line : box->toPlainText().split('\n')) {
        if (!line.simplified().isEmpty()) {
            lines << line.simplified();
        }
    }

    const QString kept = lines.join("\r\n");
    // A line break takes more room in the profile than a space, so a list too long with breaks goes on one line.
    return scanRulesOf(kept) ? kept : lines.join(' ');
}


int OptionsDialog::headers[OPTION_SITES] = {_PROXY, _SCANRULEZ, _LIMITS, _FLOWCONTROL, _LINKS, _BUILD, _SPIDER,
                                            _MIMETYPES, _BROWSERID, _LOGINDEX, _EXPERTS
                                           };

// The list on the left, in groups by what the user wants to change.
static const struct {
    int group; ///< the heading above, or -1
    int page;  ///< the number in WinHTTrack's tab order
    const char *icon;
} sideList[OPTION_SITES] = {{_UI_GROUP_COPY, 1, "filter"}, {-1, 2, "limits"}, {-1, 4, "link"}, {-1, 6, "spider"},
    {_UI_GROUP_SAVED, 5, "build"}, {-1, 7, "mime"}, {-1, 9, "log"}, {_UI_GROUP_CONNECTION, 3, "flow"}, {-1, 0, "proxy"}, {-1, 8, "browser"},
    {_UI_GROUP_ADVANCED, 10, "experts"}
};

// The profile keys of each page, to count what the user changed.
static const char *const pageKeys[OPTION_SITES] = {
    "Proxy Port ProxyType UseHTTPProxyForFTP",
    "WildCardFilters",
    "Depth ExtDepth MaxTime MaxRate MaxConn MaxLinks MaxHtml MaxOther MaxAll MaxWait",
    "Sockets TimeOut Retry RateOut RemoveTimeout RemoveRateout KeepAlive CheckCert NoCompression IPVersion Mptcp BindAddress PauseFiles MaxRetryAfter",
    "ParseAll Near Test HTMLFirst Utf8Conversion KeepWww KeepSlashes KeepQueryOrder",
    "Build BuildString Dos ISO9660 NoErrorPages NoExternalPages NoPwdInPages NoQueryStrings NoPurgeOldFiles CleanUrls KeepExtension",
    "TolerantRequests HTTP10 UpdateHack CheckType FollowRobotsTxt ParseJava CookiesFile Sitemap SitemapUrl HostAlias Cookies URLHack",
    "MIMEDefsExt1 MIMEDefsExt2 MIMEDefsExt3 MIMEDefsExt4 MIMEDefsExt5 MIMEDefsExt6 MIMEDefsExt7 MIMEDefsExt8",
    "BrowserName BrowserID osID BrowserHeaders FromEmail AcceptLanguage OtherHeaders DefaultReferer Footer",
    "StoreAllInCache NoRecatch Warc WarcFile WarcCdx Wacz WarcMaxSize Log LogType BuildTopIndex Index WordIndex MailIndex SingleFile SingleFileMaxSize Changes Manifest Events",
    "Travel GlobalTravel RewriteLinks StripQuery DebugMode TypeCheck Cache PrimaryScan",
};


int OptionsDialog::changedOn(int n, const QString &uiLanguages)
{
    int changed = 0;

    for (const QString &key : QString(pageKeys[n]).split(' ')) {
        const QVariant now = prOptions.value(key);
        const QString usual = key == QLatin1String("AcceptLanguage") ? uiLanguages : defaultOption(key).toString();
        changed += now.isValid() && now.toString().simplified() != usual.simplified();
    }

    return changed;
}


int OptionsDialog::changedOptions(const QString &uiLanguages)
{
    int changed = 0;

    for (int n = 0; n < OPTION_SITES; n++) {
        changed += changedOn(n, uiLanguages);
    }

    return changed;
}


OptionsDialog::OptionsDialog(QWidget* parent, Qt::WindowFlags fl)
    : QDialog(parent, fl)
{
    setObjectName("OptionsDialog");
    this->mainWindow = static_cast<HTTraQt*>(parent);
    QVBoxLayout *all = new QVBoxLayout(this);
    all->setContentsMargins(0, 0, 0, 0);
    frame = new SettingsFrame(this);
    all->addWidget(frame);
    frame->backButton->setText(translate(_UI_BACK_PROJECT));
    connect(frame->backButton, &QPushButton::clicked, this, &OptionsDialog::reject);
    frame->searchEdit->show();
    frame->searchEdit->setPlaceholderText(translate(_UI_SEARCH_OPTIONS));
    frame->searchEdit->setAccessibleName(translate(_UI_SEARCH_OPTIONS));
    connect(frame->searchEdit, &QLineEdit::textChanged, this, &OptionsDialog::search);
    foundLabel = makeLabel(this, Theme::Title);
    foundLabel->setObjectName("foundLabel");
    foundLabel->hide();
    frame->column->addWidget(foundLabel);

    _tabTextInfos.clear();
    tabBar = new QTabBar(this);
    tabBar->setObjectName("tabBar");
    tabBar->hide();

    for (int i = 0; i < OPTION_SITES; i++) {
        tabBar->insertTab (i, translate(headers[i]));
    }

    for (const auto &line : sideList) {
        if (line.group != -1) {
            frame->addGroup(translate(line.group));
        }

        frame->addPage(line.icon, translate(headers[line.page]))->setObjectName("page" + QString::number(line.page));
    }

    connect(frame, &SettingsFrame::pageRequested, this, [this](int n) {
        frame->searchEdit->clear();
        showPage(sideList[n].page);
    });
    connect(tabBar, &QTabBar::currentChanged, this, &OptionsDialog::switchPages);

    QHBoxLayout *footer = frame->addFooter();
    pushDefault = makeButton(this, ButtonKind::Ghost);
    buttonHelp = makeButton(this, ButtonKind::Ghost);
    buttonCancel = makeButton(this, ButtonKind::Outline);
    buttonOk = makeButton(this, ButtonKind::Primary);
    pushDefault->setObjectName("pushDefault");
    buttonHelp->setObjectName("buttonHelp");
    buttonCancel->setObjectName("buttonCancel");
    buttonOk->setObjectName("buttonOk");
    footer->addWidget(pushDefault);
    footer->addWidget(buttonHelp);
    footer->addStretch(1);
    footer->addWidget(buttonCancel);
    footer->addWidget(buttonOk);

    for (QPushButton *b : {pushDefault, buttonHelp, buttonCancel, buttonOk}) {
        setButtonLarge(b);
        b->setAutoDefault(false);
    }

    buttonOk->setDefault(true);

    pBuild = new optionsBuild(this);
    pBrowser = new optionsBrowser(this);
    pFlow = new optionsFlow(this);
    pLimits = new optionsLimits(this);
    pLinks = new optionsLinks(this);
    pProxy = new optionsProxy(this);
    pRulez = new optionsRulez(this);
    pExperts = new optionsExperts(this);
    pLog = new optionsLog(this);
    pSpider = new optionsSpider(this);
    pMime = new optionsMime(this);
    initOptionsDialog();

    connect(buttonOk, &QPushButton::clicked, this, &OptionsDialog::onOk);
    connect(buttonCancel, &QPushButton::clicked, this, &OptionsDialog::reject);
    connect(pushDefault, &QPushButton::clicked, this, &OptionsDialog::onSaveDefOptions);
    pushDefault->setToolTip(translate(_SAVE_DEFAULTS_TIP));
    buttonOk->setText(translate(_OK));
    buttonCancel->setText(translate(_CANCEL));
    buttonHelp->setText(translate(_HELP));
    pushDefault->setText(translate(_SAVEDEF));
    const bool live = this->mainWindow->global_opt != nullptr;
    setWindowTitle(translate(live ? _MODIFYOPT : _PROJECT_OPTIONS));
    frame->setPath(this->mainWindow->currentProject, windowTitle());
    connect(buttonHelp, &QPushButton::clicked, this, &OptionsDialog::onHelp);
    QAction *help = new QAction(this);
    help->setShortcut(QKeySequence(Qt::Key_F1));
    connect(help, &QAction::triggered, this, &OptionsDialog::onHelp);
    addAction(help);

    pages = {pProxy, pRulez, pLimits, pFlow, pLinks, pBuild, pSpider, pMime, pBrowser, pLog, pExperts};

    for (int i = 0; i < OPTION_SITES; i++) {
        // A fixed minimum would hide from the layout what the page's text needs.
        pages[i]->setMinimumSize(0, 0);
        pages[i]->setTitle(translate(headers[i]));
        pages[i]->setWindowTitle(translate(headers[i]));
    }

    for (const auto &line : sideList) { // a search shows the pages in the order of the list
        frame->column->addWidget(pages[line.page]);
    }

    frame->column->addStretch(1);
    pBuild->watchCleanUrlsConflicts();
    setToGUI();
    rulesAtOpen = savedText(pRulez->findChild<QTextEdit *>("scanList"));

    if (live) {
        pRulez->findChild<QLabel *>("labelExt")->setText(translate(_LIVE_RULES));
        greyNonLivePages();
    }

    for (OptionsPage *page : pages) {
        page->refreshRows();
    }

    countTimer = new QTimer(this);
    countTimer->setSingleShot(true);
    countTimer->setInterval(150);
    connect(countTimer, &QTimer::timeout, this, &OptionsDialog::countChanges);

    for (OptionsPage *page : pages) {
        for (QWidget *w : page->findChildren<QWidget *>()) {
            if (QAbstractButton *box = qobject_cast<QCheckBox *>(w)) {
                connect(box, &QAbstractButton::toggled, countTimer, qOverload<>(&QTimer::start));
            } else if (QComboBox *combo = qobject_cast<QComboBox *>(w)) {
                connect(combo, &QComboBox::currentTextChanged, countTimer, qOverload<>(&QTimer::start));
            } else if (QLineEdit *edit = qobject_cast<QLineEdit *>(w)) {
                connect(edit, &QLineEdit::textChanged, countTimer, qOverload<>(&QTimer::start));
            } else if (QTextEdit *text = qobject_cast<QTextEdit *>(w)) {
                connect(text, &QTextEdit::textChanged, countTimer, qOverload<>(&QTimer::start));
            } else if (QPlainTextEdit *plain = qobject_cast<QPlainTextEdit *>(w)) {
                connect(plain, &QPlainTextEdit::textChanged, countTimer, qOverload<>(&QTimer::start));
            }
        }
    }

    countChanges();
    showPage(RulesPage);

    QSettings s = userSettings();
    resize(s.value("sizeSettings", QSize(Theme::scaled(1000), Theme::scaled(720))).toSize());

    if (s.contains("posSettings")) {
        move(s.value("posSettings").toPoint());
    }

    fitWindow(this);
}


void OptionsDialog::countChanges()
{
    // Reads the fields as OK does, then takes the project's own values back.
    const QMap<QString, QVariant> project = prOptions;
    getFromGUI();

    for (int i = 0; i < OPTION_SITES; i++) {
        const int changed = changedOn(sideList[i].page, mainWindow->uiAcceptLanguage());
        frame->page(i)->setCount(changed > 0 ? changed : -1);
    }

    prOptions = project;
}


void OptionsDialog::showPage(int n)
{
    if (tabBar->currentIndex() == n) {
        switchPages(n);
    } else {
        tabBar->setCurrentIndex(n);
    }
}


void OptionsDialog::search(const QString &text)
{
    const QString what = text.trimmed();

    if (what.isEmpty()) {
        foundLabel->hide();
        switchPages(tabBar->currentIndex());
        return;
    }

    int found = 0;
    frame->setCurrent(-1);

    for (OptionsPage *page : pages) {
        const int here = page->search(what);
        page->setHeadingSmall(true);
        page->setVisible(here > 0);
        found += here;
    }

    foundLabel->setText(found == 0 ? translate(_UI_FOUND_NONE).arg(what) : found == 1 ? translate(_UI_FOUND_ONE).arg(what)
                        : translate(_UI_FOUND_OPTIONS).arg(QString::number(found), what));
    foundLabel->show();
    frame->column->setSpacing(24);
}


// Is @p w inside @p top? Unlike isAncestorOf(), this follows a combo box into its popup.
static bool inside(const QWidget *w, const QWidget *top)
{
    for (; w != nullptr; w = w->parentWidget()) {
        if (w == top) {
            return true;
        }
    }

    return false;
}


void OptionsDialog::greyNonLivePages()
{
    const QStringList liveKeys = this->mainWindow->liveOptionKeys();
    // The live rules path sends the Scan Rules box, which every input of its page edits.
    QList<QWidget *> live = {pRulez};

    for (const trWidgets &t : std::as_const(_tabTextInfos)) {
        if (liveKeys.contains(t.idString)) {
            live << t.wg;
        }
    }

    for (QWidget *page : pages) {
        for (QWidget *w : page->findChildren<QWidget *>()) {
            const bool keep = std::any_of(live.cbegin(), live.cend(), [w](QWidget * l) {
                return inside(w, l) || inside(l, w);
            });

            if (!keep) {
                w->setEnabled(false);
            }
        }
    }
}


OptionsDialog::~OptionsDialog()
{
    QSettings s = userSettings();
    s.setValue("posSettings", pos());
    s.setValue("sizeSettings", size());
    s.sync();

    delete pBuild;
    delete pBrowser;
    delete pFlow;
    delete pLimits;
    delete pLinks;
    delete pProxy;
    delete pRulez;
    delete pExperts;
    delete pLog;
    delete pSpider;
    delete pMime;
}


void OptionsDialog::initOptionsDialog()
{
    for (trWidgets &info : _tabTextInfos) {
        info.value = prOptions.value(info.idString);
    }
}


void OptionsDialog::getFromGUI()
{
    for (trWidgets &info : _tabTextInfos) {
        QMetaType::Type optType = static_cast<QMetaType::Type>(info.value.typeId());

        switch (info.wtype) {
            case CHECKBOX:
                info.value = static_cast<QCheckBox *>(info.wg)->isChecked() ? 1 : 0;
                break;

            case EDITLINE: {
                QLineEdit *edit = static_cast<QLineEdit *>(info.wg);
                if ( optType == QMetaType::Int) {
                    const QString text = edit->text();
                    info.value = text.isEmpty() ? -1 : text.toInt(); // an emptied field is unset again
                } else if (optType == QMetaType::LongLong) {
                    const QString text = edit->text();
                    info.value = text.isEmpty() ? qlonglong(-1) : text.toLongLong();
                } else {
                    info.value = -1;
                }

                if (optType == QMetaType::Double) {
                    info.value = readLimit(edit->text());
                }

                if (optType == QMetaType::QString) {
                    info.value = edit->text();
                }

                break;
            }

            case LABEL: {
                if (optType == QMetaType::QString) {
                    info.value = static_cast<QLabel *>(info.wg)->text();
                }

                break;
            }

            case TEXTEDIT: { // this one only for rulez->scanList
                info.value = savedText(static_cast<QTextEdit *>(info.wg));
                break;
            }

            case TEXTLINES:
                info.value = textLines(*static_cast<QPlainTextEdit *>(info.wg));
                break;

            case RADIO: // not exists
                break;

            case GROUPBOX: {
                if (optType == QMetaType::Int) {
                    info.value = static_cast<QGroupBox *>(info.wg)->isChecked() ? 1 : 0;
                }

                break;
            }

            case COMBOBOX: {
                QComboBox *combo = static_cast<QComboBox *>(info.wg);
                if (optType == QMetaType::QString) {
                    info.value = combo->currentText();
                }

                if (optType == QMetaType::Int || optType == QMetaType::Double) {
                    bool ok;
                    QString ct = combo->currentText();

                    if (ct == "" || ct == "-") {
                        if (optType == QMetaType::Int ) {
                            info.value = -1;
                        }

                        if (optType == QMetaType::Double ) {
                            info.value = -1.0;
                        }
                    } else {
                        if (optType == QMetaType::Int ) {
                            int  num = ct.toInt(&ok);

                            if (ok == true) {
                                info.value = num;
                            } else if (combo->isEditable()) {
                                info.value = -1; // a typed word is no number, so leave it unset as WinHTTrack does
                            } else {
                                info.value = combo->currentIndex();
                            }
                        } else {
                            info.value = readLimit(ct);
                        }
                    }
                }

                break;
            }
        }

        if (!info.idString.isEmpty()) { // rows with no option key
            prOptions[ info.idString ] = info.value;
        }
    }

    pBrowser->saveAccept();
    pProxy->saveProxy();
    pBuild->saveBuildString();
}


void OptionsDialog::setToGUI()
{
    for (trWidgets &info : _tabTextInfos) {
        QMetaType::Type optTypeLo = static_cast<QMetaType::Type>(info.value.typeId());// & 0x0f;

        switch (info.wtype) {
            case LABEL: {
                QLabel *label = static_cast<QLabel *>(info.wg);
                if(info.idTr != -1) {
                    QString t = translate(info.idTr);
                    label->setText(t.replace("\n", " "));
                } else {
                    QString t = translate(info.value.toInt());
                    label->setText(t.replace("\n", " "));
                }

                break;
            }

            case TEXTEDIT: { // this one only for rulez->scanList, without translation
                static_cast<QTextEdit *>(info.wg)->setPlainText(info.value.toString()); // rules are not HTML
                break;
            }

            case TEXTLINES:
                static_cast<QPlainTextEdit *>(info.wg)->setPlainText(info.value.toString());
                break;

            case BUTTON: {
                if(info.idTr != -1) {
                    static_cast<QPushButton *>(info.wg)->setText(translate(info.idTr));
                }

                break;
            }

            case CHECKBOX: {
                QCheckBox *box = static_cast<QCheckBox *>(info.wg);
                if(info.idTr != -1) {
                    QString t = translate(info.idTr);
                    box->setText(t.replace("\n", " "));
                }

                // a box with no profile key, such as a rule preset, keeps the state its page gave it
                if (optTypeLo != QMetaType::QString && !info.idString.isEmpty()) {
                    if (info.value.toInt() == 1) {
                        box->setCheckState(Qt::Checked);
                    } else {
                        box->setCheckState(Qt::Checked); // for toggling
                        box->setCheckState(Qt::Unchecked);
                    }
                }

                break;
            }

            case GROUPBOX: {
                QGroupBox *group = static_cast<QGroupBox *>(info.wg);
                if(info.idTr != -1) {
                    group->setTitle(translate(info.idTr));
                }

                if (optTypeLo == QMetaType::Int) {
                    if (info.value.toInt() == 1) {
                        group->setChecked(true);
                    } else {
                        group->setChecked(false);
                    }
                }

                break;
            }

            case COMBOBOX: {
                QComboBox *combo = static_cast<QComboBox *>(info.wg);
                if (optTypeLo == QMetaType::QString) {
                    int index = combo->findText(info.value.toString());

                    if (index >= 0) {
                        combo->setCurrentIndex(index);
                    } else {
                        QString t = info.value.toString();
                        combo->addItem(t);
                        int tInd = combo->findText(t);
                        combo->setCurrentIndex(tInd);
                    }

                    break;
                }

                int num;

                if (combo->findText("") == -1) {
                    num = info.value.toInt();

                    if (num < 0 || num >= combo->count()) {
                        num = defaultOption(info.idString).toInt(); // as WinHTTrack does for a value with no row
                    }

                    combo->setCurrentIndex(num);
                    break;
                }

                if (optTypeLo == QMetaType::Int) {
                    int pos;

                    num = info.value.toInt();

                    if ( num == -1 ) {
                        pos = combo->findText("");
                        combo->setCurrentIndex(pos);
                    } else {
                        QString st = QString::number(num);
                        insertInCombo(*combo, st);
                    }

                    break;
                }

                if (optTypeLo == QMetaType::Double) {
                    setLimit(*combo, info.value.toDouble());
                }

                break;
            }

            case RADIO: {
                if(info.idTr != -1) {
                    QString t = translate(info.idTr);
                    static_cast<QRadioButton *>(info.wg)->setText(t.replace("\n", " "));
                }

                break;
            }

            case EDITLINE: {// no translate for edit widget
                QLineEdit *edit = static_cast<QLineEdit *>(info.wg);
                if (optTypeLo == QMetaType::Int || optTypeLo == QMetaType::LongLong) {
                    if (info.value.toLongLong() == -1 ) {
                        edit->setText("");
                    } else {
                        edit->setText(QString::number(info.value.toLongLong()));
                    }

                    break;
                }

                if (optTypeLo == QMetaType::Double) {
                    setLimit(*edit, info.value.toDouble());
                    break;
                }

                if (optTypeLo == QMetaType::QString) {
                    edit->setText(info.value.toString());
                    break;
                }
            }
        }
    }

    pBrowser->loadAccept();
    pProxy->loadProxy();
    pBuild->loadBuildString();
    pBuild->updateCleanUrls();
}


void OptionsDialog::onHelp()
{
    const int n = qBound(0, tabBar->currentIndex(), OPTION_SITES - 1);
    const QString option = focusWidget() != nullptr ? focusWidget()->property("helpTopic").toString() : QString();
    mainWindow->openHelp(guideUrl(mainWindow->helpDirs, option.isEmpty() ? optionsHelpTopic(n) : option));
}


void OptionsDialog::switchPages(int n)
{
    if (n == -1) {
        return;
    }

    // As in WinHTTrack, the Scan Rules page cannot be left while it holds rules the mirror would refuse.
    if (shownPage >= 0 && pages[shownPage] == pRulez && pages[n] != pRulez && liveRulesRefused()) {
        for (int i = 0; i < OPTION_SITES; i++) { // liveRulesRefused() selected the page again, so mark it in the list too
            if (sideList[i].page == RulesPage) {
                frame->setCurrent(i);
            }
        }

        return;
    }

    shownPage = n;
    foundLabel->hide();
    frame->column->setSpacing(0);

    for (int i = 0; i < OPTION_SITES; i++) {
        pages[i]->search(QString());
        pages[i]->setHeadingSmall(false);
        pages[i]->setVisible(i == n);
    }

    for (int i = 0; i < OPTION_SITES; i++) {
        if (sideList[i].page == n) {
            frame->setCurrent(i);
        }
    }

    frame->scroll->verticalScrollBar()->setValue(0);
}


void OptionsDialog::onSaveDefOptions()
{
    if (numberRefused() || aliasesRefused()) {
        return;
    }

    // Only the defaults change here: the project takes the values on OK.
    const QMap<QString, QVariant> project = prOptions;
    getFromGUI();
    mainWindow->writeSettings(true);
    prOptions = project;
}


bool OptionsDialog::numberRefused()
{
    QWidget *page = pLimits;
    QLineEdit *bad = pLimits->unreadableField();

    if (bad == nullptr) {
        page = pFlow;
        bad = pFlow->unreadableField();
    }

    if (bad == nullptr) {
        return false;
    }

    showRefused(page, bad, _NUMBER_REFUSED);
    return true;
}


void OptionsDialog::showRefused(QWidget *page, QWidget *field, int message)
{
    const int index = std::find(pages.begin(), pages.end(), page) - pages.begin();
    tabBar->setCurrentIndex(index);

    if (tabBar->currentIndex() != index) { // the Scan Rules page kept the focus, and its tip says why
        return;
    }

    frame->searchEdit->clear();
    field->setFocus();

    if (OptionRow *row = pages[index]->rowOf(field)) {
        row->showError(translate(message));
        frame->scroll->ensureWidgetVisible(row);
    }

    if (QLineEdit *edit = qobject_cast<QLineEdit *>(field)) {
        edit->selectAll();
    }

    QApplication::beep();
}


bool OptionsDialog::aliasesRefused()
{
    QPlainTextEdit *box = pSpider->aliasesTooLong();

    if (box == nullptr) {
        return false;
    }

    showRefused(pSpider, box, _HOST_ALIAS_LONG);
    return true;
}


bool OptionsDialog::liveRulesRefused()
{
    if (mainWindow->global_opt == nullptr) {
        return false;
    }

    QTextEdit *rules = pRulez->findChild<QTextEdit *>("scanList");
    const QString edited = savedText(rules);
    const bool unreadable = liveRulesUnreadable(rulesAtOpen, edited);
    const QString bad = unreadable ? QString() : liveRefusedRule(rulesAtOpen, edited);

    if (!unreadable && bad.isEmpty()) {
        pRulez->findChild<QLabel *>("labelExt")->setText(translate(_LIVE_RULES)); // drop a stale refusal
        return false;
    }

    pRulez->findChild<QLabel *>("labelExt")->setText(translate(_LIVE_RULES_BAD) + (bad.isEmpty() ? QString() : "\n" + bad));
    tabBar->setCurrentIndex(std::find(pages.begin(), pages.end(), pRulez) - pages.begin());
    pRulez->showText(true);
    rules->setFocus();
    QApplication::beep();
    return true;
}


void OptionsDialog::onOk()
{
    // As in WinHTTrack, rules the running mirror would refuse keep the dialog open with the edit.
    if (liveRulesRefused()) {
        return;
    }

    if (numberRefused() || aliasesRefused()) {
        return;
    }

    getFromGUI();

    if (mainWindow->global_opt != nullptr) { // as in WinHTTrack, the wizard keeps them in memory until Finish
        mainWindow->writeSettings(false);
    }

    accept();
}





