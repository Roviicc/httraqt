// SPDX-License-Identifier: GPL-3.0-or-later

#include "includes/PreferencesDialog.h"

#include <QAction>
#include <QActionGroup>
#include <QCheckBox>
#include <QComboBox>
#include <QTimer>
#include <QVBoxLayout>

#include "includes/SettingsFrame.h"
#include "includes/fitscreen.h"
#include "includes/httraqt.h"
#include "includes/uikit.h"

static QString text(int id)
{
    return cTranslator::translate(id);
}


PreferencesDialog::PreferencesDialog(HTTraQt *window) : QDialog(window), mainWindow(window)
{
    setObjectName("PreferencesDialog");
    (new QVBoxLayout(this))->setContentsMargins(0, 0, 0, 0);
    build();
    resize(Theme::scaled(960), Theme::scaled(600));
    fitWindow(this);
}


void PreferencesDialog::build()
{
    delete frame;
    pages.clear();
    setWindowTitle(text(_UI_PREFERENCES));
    frame = new SettingsFrame(this);
    layout()->addWidget(frame);
    frame->backButton->setText(text(_UI_BACK_MIRRORS));
    connect(frame->backButton, &QPushButton::clicked, this, &QDialog::accept);
    frame->setPath(QString(), text(_UI_PREFERENCES));
    connect(frame, &SettingsFrame::pageRequested, this, &PreferencesDialog::showPage);

    const auto page = [this](const QString & icon, const QString & name) {
        frame->addPage(icon, name);
        QWidget *w = new QWidget;
        QVBoxLayout *column = new QVBoxLayout(w);
        column->setContentsMargins(0, 0, 0, 0);
        column->setSpacing(16);
        QLabel *title = makeLabel(w, Theme::Title);
        title->setText(name);
        column->addWidget(title);
        frame->column->addWidget(w);
        pages << w;
        return column;
    };
    const auto row = [this](RowCard * card, const QString & name, const QString & help, QWidget * control) {
        SettingRow *r = new SettingRow(card);
        r->nameLabel()->setText(name);
        r->setHelp(help);
        control->setAccessibleName(name);
        r->setControl(control);
        card->addRow(r);
    };

    QVBoxLayout *look = page("globe", text(_UI_LANGUAGE_THEME));
    languageBox = new QComboBox(this);
    languageBox->setObjectName("languageBox");

    for (QAction *a : mainWindow->languages()->actions()) {
        languageBox->addItem(a->text().remove('&'), a->data());

        if (a->isChecked()) {
            languageBox->setCurrentIndex(languageBox->count() - 1);
        }
    }

    themeBox = new QComboBox(this);
    themeBox->setObjectName("themeBox");
    themeBox->addItems({text(_UI_THEME_SYSTEM), text(_UI_THEME_LIGHT), text(_UI_THEME_DARK)}); // the order of Theme::Mode
    themeBox->setCurrentIndex(Theme::mode());

    for (QComboBox *box : {languageBox, themeBox}) {
        box->setFixedWidth(Theme::scaled(280));
        RowCard *card = new RowCard(this);
        const bool language = box == languageBox;
        row(card, text(language ? _UI_LANGUAGE : _UI_THEME), text(language ? _UI_LANGUAGE_HELP : _UI_THEME_HELP), box);
        look->addWidget(card);
    }

    connect(languageBox, &QComboBox::activated, this, [this](int n) {
        mainWindow->languages()->actions().at(n)->trigger();
        QTimer::singleShot(0, this, [this] { // after the box is done, because it goes away
            build();
            languageBox->setFocus();
        });
    });
    connect(themeBox, &QComboBox::activated, this, [](int n) {
        Theme::saveMode(Theme::Mode(n));
        Theme::setMode(Theme::Mode(n));
    });

    QVBoxLayout *notice = page("bell", text(_UI_MIRROR_ENDS));
    QCheckBox *sound = new QCheckBox(this);
    sound->setObjectName("noticeSwitch");
    setSwitch(sound);
    sound->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    sound->setChecked(mainWindow->endNoticeAct->isChecked());
    connect(sound, &QCheckBox::toggled, mainWindow->endNoticeAct, &QAction::setChecked);
    RowCard *noticeCard = new RowCard(this);
    row(noticeCard, text(_END_NOTICE), text(_UI_NOTICE_HELP), sound);
    notice->addWidget(noticeCard);

    QVBoxLayout *options = page("settings", text(_UI_DEFAULT_OPTIONS));
    const struct {
        QAction *action;
        int help;
        int button;
    } files[] = {{mainWindow->loadDefOptAct, _UI_LOADDEF_HELP, _UI_LOAD}, {mainWindow->saveOptAct, _UI_SAVEDEF_HELP, _UI_SAVE},
        {mainWindow->resetOptToDefAct, _UI_RESETDEF_HELP, _UI_RESET}, {mainWindow->loadOptAct, _UI_LOADOPT_HELP, _UI_OPEN_FILE},
        {mainWindow->saveOptAsAct, _UI_SAVEOPT_HELP, _UI_SAVE_FILE}
    };
    RowCard *card = nullptr;

    for (const auto &f : files) {
        if (card == nullptr || f.action == mainWindow->loadOptAct) {
            card = new RowCard(this);
            options->addWidget(card);
        }

        QPushButton *b = makeButton(this);
        b->setText(text(f.button));
        b->setEnabled(f.action->isEnabled());
        connect(b, &QPushButton::clicked, f.action, &QAction::trigger);
        row(card, f.action->text().remove('&'), text(f.help), b);
        b->setAccessibleName(f.action->text().remove('&'));
    }

    frame->column->addStretch(1);
    showPage(shown);
}


void PreferencesDialog::showPage(int n)
{
    shown = n;
    frame->setCurrent(n);

    for (int i = 0; i < pages.size(); i++) {
        pages[i]->setVisible(i == n);
    }
}


void HTTraQt::showPreferences()
{
    PreferencesDialog dialog(this);
    dialog.exec();
}
