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

#include <iterator>
#include <QFileDialog>
#include <QFileInfo>
#include <QLabel>
#include <QRegularExpression>
#include <QTextBlock>
#include <QTextEdit>
#include <QVBoxLayout>
#include <QApplication>
#include <QClipboard>
#include <QComboBox>
#include <QDialog>
#include <QEvent>
#include <QFile>
#include <QMessageBox>
#include <QPushButton>
#include <QStringList>
#include <QTextCursor>
#include <QUrl>

#include "includes/httraqt.h"
#include "includes/OptionsTab.h"
#include "includes/ConfirmTab.h"
#include "includes/NewProjTab.h"
#include "includes/uikit.h"
#include "../options/includes/OptionsDialog.h"
#include "includes/InsertUrlDialog.h"
#include "includes/loginbackend.h"
#include "includes/loginbundle.h"
#include "includes/projectfiles.h"
#include "includes/resourcedirs.h"
#include "includes/droppedurls.h"
#include "includes/urllogin.h"


class InsertUrlDialog;

// _MOD05 is "Update Mode" and _MOD06 "Resume Mode", so Continue (5) takes _MOD06.
int OptionsTab::hl01[] = { _MOD00, _MOD01, _MOD02, _MOD03, _MOD04, _MOD06, _MOD05};

OptionsTab::OptionsTab(QWidget *parent, Qt::WindowFlags fl)
    : QWidget(parent, fl)
{
    this->mainWindow = static_cast<HTTraQt*>(parent);
    setObjectName("OptionsTab");

    banner = new Banner(this);
    banner->setObjectName("existingBanner");
    banner->hide();
    label03 = makeLabel(this, Theme::BodyStrong);
    textEdit = new QTextEdit(this);
    label03_2 = makeLabel(this, Theme::Small, Theme::TextSecondary, true);
    label1286 = new QLabel(this);
    label1286->hide();
    label04 = makeButton(this);
    label05_2 = makeButton(this);
    label12 = makeButton(this);
    loginButton = makeButton(this);
    label02 = makeLabel(this, Theme::BodyStrong);
    comboAction = new QComboBox(this);
    label01 = makeButton(this);
    label02->setBuddy(comboAction);
    label03->setBuddy(textEdit);

    const QList<QPair<QWidget *, const char *> > names = {{label03, "label03"}, {textEdit, "textEdit"}, {label03_2, "label03_2"}, {label1286, "label1286"},
        {label04, "label04"}, {label05_2, "label05_2"}, {label12, "label12"}, {loginButton, "loginButton"}, {label02, "label02"},
        {comboAction, "comboAction"}, {label01, "label01"}
    };

    for (const QPair<QWidget *, const char *> &n : names) {
        n.first->setObjectName(n.second);
    }

    textEdit->setAcceptRichText(false);
    textEdit->setTabChangesFocus(true);
    textEdit->document()->setDocumentMargin(8);
    Theme::setType(textEdit, Theme::Mono);
    comboAction->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    comboAction->setMinimumContentsLength(8);
    comboAction->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);

    QVBoxLayout *column = new QVBoxLayout(this);
    column->setContentsMargins(24, 0, 24, 0);
    column->setSpacing(6);
    column->addWidget(banner);
    column->addSpacing(2);
    column->addWidget(label03);
    column->addWidget(textEdit, 1);
    column->addWidget(label03_2);
    QWidget *buttons = new QWidget(this);
    FlowLayout *flow = new FlowLayout(buttons, 8);

    for (QPushButton *b : {label04, label05_2, label12, loginButton}) {
        flow->addWidget(b);
    }

    listChip = new Chip(buttons, "file");
    listChip->setObjectName("listChip");
    loginChip = new Chip(buttons, "user");
    loginChip->setObjectName("loginChip");
    flow->addWidget(listChip);
    flow->addWidget(loginChip);
    listChip->hide();
    loginChip->hide();
    column->addWidget(buttons);
    column->addSpacing(10);

    // The project's fields and the start time have their own classes, but one page shows them all.
    column->addWidget(mainWindow->newProjTab());
    QWidget *action = new QWidget(this);
    QVBoxLayout *actionColumn = new QVBoxLayout(action);
    actionColumn->setContentsMargins(0, 0, 0, 0);
    actionColumn->setSpacing(6);
    actionColumn->addWidget(label02);
    actionColumn->addWidget(comboAction);
    mainWindow->newProjTab()->setActionField(action);
    column->addSpacing(10);

    RowCard *card = new RowCard(this);
    card->setFill(Theme::Raised, Theme::Line);
    optionsRow = new SettingRow(card);
    optionsRow->nameLabel()->setObjectName("label06");
    optionsRow->setControl(label01);
    card->addRow(optionsRow);
    mainWindow->confirmTab()->addRows(card);
    column->addWidget(card);

    comb01 = LISTDEF_10;

    comboAction->insertItems(0, translatedList(comb01));

    comboAction->setCurrentIndex(0);

    connect(label01, &QPushButton::clicked, this, &OptionsTab::onSetOptions);
    connect(label04, &QPushButton::clicked, this, &OptionsTab::onAddURL);
    connect(label05_2, &QPushButton::clicked, this, &OptionsTab::onGetClipboard);
    connect(label12, &QPushButton::clicked, this, &OptionsTab::onURLList);
    connect(comboAction, &QComboBox::currentIndexChanged, this, &OptionsTab::showHelp);
    connect(textEdit, &QTextEdit::textChanged, this, [this] {
        // A line is judged once the user is done with it, but a mark goes as soon as the line is right.
        if (!textEdit->extraSelections().isEmpty()) {
            checkAddresses();
        }

        emit edited();
    });
    connect(listChip, &Chip::removeClicked, this, [this] {
        setUrlListFile(QString());
        emit edited();
    });
    connect(loginChip, &Chip::removeClicked, this, [this] {
        mainWindow->forgetProjectLogin(mainWindow->currentProjectDir());
        showLoginCookies(0);
    });

    const std::function<void(const QStringList &)> addUrls = [this](const QStringList & urls) {
        appendUrls(urls);
    };
    // QTextEdit already takes dropped text.
    textEdit->viewport()->installEventFilter(new UrlDropFilter(textEdit, UrlDropFilter::FilesAndLinks, addUrls));
    // As in WinHTTrack, a drop anywhere else on the page adds the URLs too.
    installEventFilter(new UrlDropFilter(this, UrlDropFilter::FilesLinksAndText, addUrls));
    setAcceptDrops(true);

    connect(loginButton, &QPushButton::clicked, this, [this]() {
        browserLogin();
    });
    updateLoginButton();
    showHelp();
}


void OptionsTab::changeEvent(QEvent *event)
{
    if (event->type() == QEvent::FontChange) {
        fitUrlBoxMinimum();
    }

    QWidget::changeEvent(event);
}


void OptionsTab::fitUrlBoxMinimum()
{
    const int margins = 2 * (textEdit->frameWidth() + qCeil(textEdit->document()->documentMargin()));
    const int lines = textEdit->fontMetrics().lineSpacing() * 4 + margins;
    textEdit->setFixedHeight(qMax(Theme::scaled(88), lines));
}


void OptionsTab::appendUrls(const QStringList &urls)
{
    QString st = textEdit->toPlainText();

    if (!st.isEmpty() && !st.endsWith('\n')) {
        st += '\n';
    }

    textEdit->setPlainText(st + urls.join('\n') + '\n');
}


void OptionsTab::onGetClipboard()
{
    QClipboard *clipboard = QApplication::clipboard();
    QString originalText = clipboard->text();

    originalText = getAndTestUrlString(originalText);

    if (originalText.length() > 0) {
        appendUrls({originalText});
    } else {
        MessageBox::exec(this, translate(_ERR), translate(_WRONGURLS), QMessageBox::Warning);
    }
}


void OptionsTab::updateLastAction()
{
    const int pos = comboAction->currentIndex();

    // Only "Download" or a continue action becomes Update/Continue, as in WinHTTrack.
    if (pos != 0 && !isContinueAction(pos)) {
        return;
    }

    QString dirName = mainWindow->currentProjectDir();

    if (hasMirrorCache(dirName)) {
        if (!QFile::exists(dirName + "/hts-cache/interrupted.lock") && !QFile::exists(dirName + "/hts-in_progress.lock")) {
            comboAction->setCurrentIndex(LAST_ACTION);
        } else {
            comboAction->setCurrentIndex(LAST_ACTION - 1);
        }
    }
}


QString OptionsTab::getAndTestUrlString(const QString st)
{
    // The engine reads a bare host:port as http, which QUrl alone refuses.
    if (!st.isEmpty() && (QUrl(st).isValid() || QUrl("http://" + st).isValid())) {
        return st;
    }

    return "";
}


void OptionsTab::translateTab()
{
    fitUrlBoxMinimum();

    const int action = comboAction->currentIndex();
    comboAction->clear();
    comboAction->insertItems(0, translatedList(comb01));
    comboAction->setCurrentIndex(qMax(action, 0)); // a language change keeps the action

    label05_2->setText(translate(_GETCLIPBOARD));

    label01->setText(translate(_SET_OPT));
    label02->setText(QString(translate(_ACTION)).remove(':'));
    label03->setText(translate(_WEB_ADDR));
    label04->setText(translate(_ADD_URL));
    optionsRow->nameLabel()->setText(QString(translate(_PREFS_OPT)).remove(':'));
    label12->setText(translate(_URLLIST_LABEL));
    label12->setToolTip(translate(_URL_FILE_TIP));
    label01->setToolTip(translate(_SET_OPT_TIP));
    comboAction->setToolTip(translate(_ACTION_TIP));
    label04->setToolTip(translate(_ADD_URL_TIP));
    textEdit->setToolTip(translate(_WEB_ADDR_TIP));
    textEdit->setPlaceholderText("https://");
    loginButton->setText(translate(_LOGIN_BROWSER));
    updateLoginButton();
    updateOptionCount();
    updateChips();
    showHelp();
}


void OptionsTab::updateOptionCount()
{
    const int changed = OptionsDialog::changedOptions(mainWindow->uiAcceptLanguage());
    optionsRow->setHelp(changed == 0 ? translate(_UI_DEFAULT_OPTIONS) : changed == 1 ? translate(_UI_CHANGED_ONE)
                        : translate(_UI_CHANGED_OPTIONS).arg(changed));
}


void OptionsTab::setUrlListFile(const QString &path)
{
    label1286->setText(path);
    updateChips();
}


void OptionsTab::updateChips()
{
    const QString list = urlListFile();
    listChip->setVisible(!list.isEmpty());

    if (!list.isEmpty()) {
        listChip->setText(QFileInfo(list).fileName(), list, translate(_UI_REMOVE));
    }

    loginChip->setVisible(loginCookies > 0);

    if (loginCookies > 0) {
        loginChip->setText(translate(_LOGIN_COOKIES).section('.', 0, 0).replace("%d", QString::number(loginCookies)), QString(), translate(_LOGIN_CLEAR));
    }
}


void OptionsTab::showLoginCookies(int cookies)
{
    loginCookies = cookies;
    updateChips();
}


bool OptionsTab::hasAddresses() const
{
    return !urlListFile().isEmpty() || !textEdit->toPlainText().trimmed().isEmpty();
}


// Is @p line surely no address? The engine takes bare hosts, host:port and file names, so only a broken scheme counts.
static bool isBrokenAddress(const QString &line)
{
    static const QRegularExpression scheme("^([A-Za-z][A-Za-z0-9+.-]*):(/+)");
    const QString word = line.trimmed().section(' ', 0, 0);

    if (word.isEmpty() || word.startsWith('+') || word.startsWith('-') || word.startsWith('#')) {
        return false;
    }

    const QRegularExpressionMatch m = scheme.match(word);

    if (!m.hasMatch()) {
        return word.contains(' ');
    }

    const QString name = m.captured(1).toLower();

    if (name == "file") {
        return false;
    }

    return !QStringList({"http", "https", "ftp"}).contains(name) || m.capturedLength(2) < 2;
}


int OptionsTab::checkAddresses()
{
    QList<QTextEdit::ExtraSelection> marks;
    int first = 0;

    for (QTextBlock line = textEdit->document()->begin(); line.isValid(); line = line.next()) {
        if (!isBrokenAddress(line.text())) {
            continue;
        }

        QTextEdit::ExtraSelection mark;
        mark.cursor = QTextCursor(line);
        mark.cursor.movePosition(QTextCursor::EndOfBlock, QTextCursor::KeepAnchor);
        mark.format.setForeground(Theme::color(Theme::Danger));
        marks << mark;

        if (first == 0) {
            first = line.blockNumber() + 1;
        }
    }

    textEdit->setExtraSelections(marks);
    setFieldError(textEdit, first > 0);

    if (first > 0) {
        Theme::setTone(label03_2, Theme::Danger);
        label03_2->setText(translate(_UI_BAD_LINE).arg(first));
    } else {
        showHelp();
    }

    return first;
}


void OptionsTab::onAddURL()
{
    InsertUrlDialog dUrl(mainWindow);
    mainWindow->addHelpKey(&dUrl, helpUrl(mainWindow->helpDirs, helpContentsPage));

    if (dUrl.exec() == QDialog::Rejected || dUrl.m_urladr.trimmed().isEmpty()) {
        return;
    }

    QString urlString = getAndTestUrlString(urlWithLogin(dUrl.m_urllogin, dUrl.m_urlpass, dUrl.m_urladr));

    if (urlString.length() > 0) {
        appendUrls({urlString});
    } else {
        MessageBox::exec(this, translate(_ERR), translate(_WRONGURLS), QMessageBox::Warning);
    }
}


void OptionsTab::updateLoginButton()
{
    const QString why = mainWindow->loginUnavailable();
    loginButton->setVisible(mainWindow->hasLoginBackend());
    loginButton->setEnabled(why.isEmpty() && !loginOpen);
    loginButton->setToolTip(why.isEmpty() ? translate(_LOGIN_BROWSER_TIP) : why);
}


void OptionsTab::browserLogin()
{
    int begin = 0;
    int end = 0;
    QUrl start(loginPickAddress(textEdit->toPlainText(), textEdit->textCursor().selectionStart(), &begin, &end));

    if (!isWebUrl(start)) {
        MessageBox::exec(this, translate(_ERR), translate(_LOGIN_NO_ADDRESS), QMessageBox::Warning);
        return;
    }

    // The login belongs to a project folder, so the project needs its name first.
    if (!mainWindow->settleProject()) {
        return;
    }

    // An address kept by an earlier login carries the bundle suffix as its fragment.
    start.setFragment(QString());
    int unused = 0;
    const int rank = loginFindAddress(textEdit->toPlainText().left(begin), start, -1, &unused, &unused);

    const hts_browser_login_id id = mainWindow->openLoginWindow(start, [this, start, rank](const LoginSessionEnd & session) {
        loginOpen = false;
        updateLoginButton();

        // Closing the window cancels, and only the Done button accepts.
        if (!session.done()) {
            return;
        }

        LoginBundle b = session.bundle(loginSafeUrl(pickLanded(session.finalUrl, start)));

        hts_init();
        const LoginBundleResult r = loginBundleCheck(b);

        if (!r.ok) {
            MessageBox::exec(this, translate(_ERR), translate(_LOGIN_REFUSED) + " " + r.error, QMessageBox::Warning);
            return;
        }

        // A login with no cookie holds nothing, so the saved login and its address suffix stay.
        if (r.cookies > 0) {
            b.name = r.name;
            mainWindow->holdLogin(b);
            showLoginCookies(r.cookies);

            int from = 0;
            int to = 0;

            if (loginFindAddress(textEdit->toPlainText(), start, rank, &from, &to) > rank) {
                QTextCursor c(textEdit->document());
                c.setPosition(from);
                c.setPosition(to, QTextCursor::KeepAnchor);
                c.insertText(r.url);
            } else {
                appendUrls({r.url});
            }
        }

        for (const LoginNotice &n : loginNotices(start, b.url, r, &cTranslator::translate)) {
            MessageBox::exec(this, translate(n.warning ? _WARNING : _INFO), n.text,
                             n.warning ? QMessageBox::Warning : QMessageBox::Information);
        }
    });

    if (id != 0) {
        loginOpen = true;
        updateLoginButton();
    }
}


void OptionsTab::showHelp()
{
    int pos = comboAction->currentIndex();

    if (pos < 0 || pos >= static_cast<int>(std::size(hl01))) { // the combo is being refilled
        return;
    }

    // The action box names the mode already, so only the advice below the title is shown.
    const QString advice = translate(hl01[pos]);
    label03_2->setText(advice.contains("\n\n") ? advice.section("\n\n", 1).replace('\n', ' ').trimmed() : advice);
    Theme::setTone(label03_2, Theme::TextSecondary);
}


void OptionsTab::onURLList()
{
    QString str = translate(_URLLIST);
    QString name = QFileDialog::getOpenFileName(this, translate(_OPENFILE), mainWindow->currentWorkDir, str);

    // The engine reads the file itself (-%L), so its addresses stay out of the box.
    if (!name.isEmpty()) {
        setUrlListFile(name);
        emit edited();
    }
}


void OptionsTab::onSetOptions()
{
    OptionsDialog oDia(mainWindow);
    oDia.exec();
    updateOptionCount();
}


QString OptionsTab::urlListFile() const
{
    return label1286->text().trimmed();
}


bool OptionsTab::testIt()
{
    QString listOfUrls;
    QStringList urls;
    // A URL list file alone is enough to start.
    bool found = !urlListFile().isEmpty();

    listOfUrls = textEdit->toPlainText();

    // An empty box only takes the focus, as in WinHTTrack.
    if (!found && listOfUrls.trimmed().isEmpty()) {
        textEdit->setFocus();
        return false;
    }

    urls = listOfUrls.split("\n");
    // Blank lines go when the page is left, never while the user types.
    QStringList kept = urls;
    kept.removeAll(QString());

    if (kept.size() != urls.size()) {
        listOfUrls = kept.join("\n") + "\n";
        textEdit->setPlainText(listOfUrls);
    }

    for (QStringList::Iterator i = urls.begin(); i != urls.end(); i++) {
        QString result;
        result = getAndTestUrlString(*i);

        if (result.length() > 0) {
            found = true;
            break;
        }
    }

    if (found == true) {
        mainWindow->SetProfile("CurrentUrl", listOfUrls);
    } else {
        MessageBox::exec(this, translate(_ERR), translate(_WRONGURLS), QMessageBox::Warning);
    }

    const QString urlFile = urlListFile();

    if (urlFile.length() > 0) {
        mainWindow->SetProfile("CurrentURLList", urlFile);
    }

    int action;
    action = comboAction->currentIndex();

    mainWindow->SetProfile("CurrentAction", action);
    return (found);
}



