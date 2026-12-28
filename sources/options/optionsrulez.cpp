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

#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QGridLayout>
#include <iterator>

#include "includes/optionsrulez.h"
#include "includes/OptionsDialog.h"
#include "../main/includes/httraqt.h"
#include "../main/includes/icons.h"
#include "../main/includes/scanrules.h"


optionsRulez::optionsRulez(QWidget* parent, Qt::WindowFlags fl)
    : OptionsPage(parent, fl), Ui::rulezForm()
{
    setupUi(this);

    rulezForm::comboBox2008->addItems(cTranslator::translatedList(LISTDEF_1));

    connect(rulezForm::comboBox2008, &QComboBox::currentIndexChanged, this, &optionsRulez::onRuleType);
    onRuleType(rulezForm::comboBox2008->currentIndex());

    ext[0] = rulePresetImages;
    ext[1] = rulePresetArchives;
    ext[2] = rulePresetMovies;

    chk[0] = rulezForm::label1021_3;
    chk[1] = rulezForm::label1022_2;
    chk[2] = rulezForm::label1023;

    for (int i = 0; i < PRESETS; i++) {
        connect(chk[i], &QCheckBox::clicked, this, &optionsRulez::onInc);
    }

    rulezForm::scanList->setToolTip(this->dialog->translate(_FILTERS_TIP));
    rulezForm::comboBox2008->setToolTip(this->dialog->translate(_FILTER_RULE_TIP));
    rulezForm::lineEdit356->setToolTip(this->dialog->translate(_FILTER_KEYWORDS_TIP));
    rulezForm::label1094->setToolTip(this->dialog->translate(_ADD_INCLUDE_TIP));
    rulezForm::label1093->setToolTip(this->dialog->translate(_ADD_EXCLUDE_TIP));
    for (QCheckBox *box : {rulezForm::label1021_3, rulezForm::label1022_2, rulezForm::label1023}) {
        box->setToolTip(this->dialog->translate(_SCAN_TYPE_TIP));
    }

    initTextPoints();

    connect(rulezForm::label1094, &QPushButton::clicked, this, &optionsRulez::onIncludedLinks);
    connect(rulezForm::label1093, &QPushButton::clicked, this, &optionsRulez::onExcludedLinks);

    connect(rulezForm::scanList, &QTextEdit::textChanged, this, &optionsRulez::setScanRulezToGUI);
    arrange();
}


void optionsRulez::arrange()
{
    using F = Ui::rulezForm;
    startRows();
    addBlock(F::labelHelp);
    F::labelHelp->setWordWrap(true);
    Theme::setTone(F::labelHelp, Theme::TextSecondary);

    newCard();
    QWidget *presets = new QWidget(card);
    QHBoxLayout *line = new QHBoxLayout(presets);
    line->setContentsMargins(16, 12, 16, 12);
    line->setSpacing(16);
    QLabel *always = makeLabel(presets, Theme::BodyStrong);
    always->setText(this->dialog->translate(_UI_ALWAYS_INCLUDE));
    line->addWidget(always, 1);

    for (QCheckBox *box : {F::label1021_3, F::label1022_2, F::label1023}) {
        line->addWidget(box);
        box->show();
    }

    card->addRow(presets);

    newCard();
    list = new QWidget(card);
    listColumn = new QVBoxLayout(list);
    listColumn->setContentsMargins(0, 0, 0, 0);
    listColumn->setSpacing(0);
    card->addRow(list);
    listCard = card;
    F::scanList->setAccessibleName(this->dialog->translate(_FILTERS_TIP));
    F::scanList->setMinimumHeight(Theme::scaled(180));
    Theme::setType(F::scanList, Theme::Mono);
    addBlock(F::scanList);

    QWidget *below = new QWidget(this);
    QHBoxLayout *left = new QHBoxLayout(below);
    left->setContentsMargins(0, 0, 0, 0);
    textButton = makeButton(below, ButtonKind::Ghost);
    textButton->setObjectName("rulesAsText");
    left->addWidget(textButton);
    left->addStretch(1);
    addBlock(below);
    connect(textButton, &QPushButton::clicked, this, [this] {
        showText(!asText);
    });

    newCard();
    QWidget *add = new QWidget(card);
    QGridLayout *grid = new QGridLayout(add);
    grid->setContentsMargins(16, 12, 16, 12);
    grid->setSpacing(8);
    QLabel *addTitle = makeLabel(add, Theme::BodyStrong);
    addTitle->setText(this->dialog->translate(_ADD_SCAN_RULE));
    grid->addWidget(addTitle, 0, 0, 1, 4);
    grid->addWidget(F::comboBox2008, 1, 0);
    grid->addWidget(F::lineEdit356, 1, 1);
    grid->addWidget(F::label1094, 1, 2);
    grid->addWidget(F::label1093, 1, 3);
    grid->addWidget(F::labelExample, 2, 0, 1, 4);
    grid->setColumnStretch(0, 3);
    grid->setColumnStretch(1, 2);
    F::comboBox2008->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    F::comboBox2008->setMinimumContentsLength(12);
    F::comboBox2008->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    F::comboBox2008->setAccessibleName(this->dialog->translate(_CRITERION));
    F::lineEdit356->setAccessibleName(this->dialog->translate(_STRING));
    F::labelExample->setWordWrap(true);
    Theme::setType(F::labelExample, Theme::Small);
    Theme::setTone(F::labelExample, Theme::TextSecondary);
    F::label1094->setText(this->dialog->translate(_UI_INCLUDE));
    F::label1093->setText(this->dialog->translate(_UI_EXCLUDE));

    for (QWidget *w : {static_cast<QWidget *>(F::comboBox2008), static_cast<QWidget *>(F::lineEdit356), static_cast<QWidget *>(F::label1094),
                       static_cast<QWidget *>(F::label1093), static_cast<QWidget *>(F::labelExample)}) {
        w->show();
    }

    card->addRow(add);
    addBlock(F::labelExt);
    F::labelExt->setWordWrap(true);
    Theme::setTone(F::labelExt, Theme::TextSecondary);
    showText(false);
}


void optionsRulez::showText(bool on)
{
    asText = on;
    rulezForm::scanList->setVisible(on);
    listCard->setVisible(!on);
    textButton->setText(dialog->translate(on ? _UI_SHOW_LIST : _UI_EDIT_TEXT));
    fillList();
}


void optionsRulez::fillList()
{
    if (asText) {
        return; // it fills when it shows
    }

    while (QLayoutItem *item = listColumn->takeAt(0)) {
        item->widget()->hide();
        item->widget()->deleteLater(); // a click on one of its buttons may still run
        delete item;
    }

    // Words of the same sign on one line make one row, so a preset of twenty words does not fill the page.
    struct Rule {
        QChar sign;
        QStringList words;
    };
    QList<Rule> rules;

    for (const QString &line : rulezForm::scanList->toPlainText().split('\n')) {
        bool first = true;

        for (const QString &word : engineWords(line)) {
            const QChar sign = word.startsWith('+') || word.startsWith('-') ? word[0] : QChar('?');

            if (first || rules.last().sign != sign) {
                rules << Rule{sign, {}};
            }

            rules.last().words << word;
            first = false;
        }
    }

    const auto add = [this](QWidget * w) {
        if (listColumn->count() > 0) {
            listColumn->addWidget(new Hairline(list));
        }

        listColumn->addWidget(w);
    };

    if (rules.isEmpty()) {
        QLabel *none = makeLabel(list, Theme::Body, Theme::TextSecondary);
        none->setText(dialog->translate(_UI_NO_RULES));
        none->setContentsMargins(16, 12, 16, 12);
        add(none);
        return;
    }

    for (const Rule &rule : std::as_const(rules)) {
        QWidget *row = new QWidget(list);
        QHBoxLayout *line = new QHBoxLayout(row);
        line->setContentsMargins(16, 6, 8, 6);
        line->setSpacing(12);
        const bool refused = rule.sign == '?';
        const bool include = rule.sign == '+';
        const QString text = rule.words.join(' ');
        StatusLabel *what = new StatusLabel(row);
        what->setStatus(refused ? "failed" : include ? "plus" : "minus", dialog->translate(refused ? _UI_REFUSED : include ? _UI_INCLUDE : _UI_EXCLUDE),
                        refused ? Theme::Danger : include ? Theme::Success : Theme::TextSecondary);
        what->setMinimumWidth(Theme::scaled(88));
        line->addWidget(what);
        ElidedLabel *words = new ElidedLabel(row, Theme::Mono);
        words->setText(text);
        line->addWidget(words, 1);
        ElidedLabel *note = new ElidedLabel(row, Theme::Small, refused ? Theme::Danger : Theme::TextSecondary);
        note->setText(refused ? dialog->translate(_UI_RULE_IGNORED) : text == ext[0] ? dialog->translate(_IMAGES)
                      : text == ext[1] ? dialog->translate(_ARCHIVES) : text == ext[2] ? dialog->translate(_MULTIMEDIA) : QString());
        line->addWidget(note);
        QPushButton *remove = makeButton(row, ButtonKind::IconOnly, "close");
        remove->setToolTip(dialog->translate(_UI_REMOVE));
        remove->setAccessibleName(dialog->translate(_UI_REMOVE) + " " + text);

        if (!Icons::has("close")) {
            remove->setText(QString(QChar(0x00d7)));
        }

        line->addWidget(remove);
        connect(remove, &QPushButton::clicked, this, [this, words = rule.words] {
            rulezForm::scanList->setPlainText(withoutRules(rulezForm::scanList->toPlainText(), words));
            textButton->setFocus();
        });
        add(row);
    }
}


int optionsRulez::search(const QString &what)
{
    const bool found = what.isEmpty() || windowTitle().contains(what, Qt::CaseInsensitive);

    // The rules are no list of options, so the page shows as a whole or not at all.
    OptionsPage::search(QString());

    if (found) {
        showText(asText);
    }

    return found && !what.isEmpty() ? 1 : 0;
}


void optionsRulez::initTextPoints()
{
    *opts << trWidgets {
        rulezForm::labelHelp, _USE_WILDCARDS, "", LABEL,  0
    };
    *opts << trWidgets {
        rulezForm::textLabel1, _CRITERION, "", LABEL,  0
    };
    *opts << trWidgets {
        rulezForm::textLabel2, _STRING, "", LABEL,  0
    };
    *opts << trWidgets {
        rulezForm::labelExt, _TIP_GIF, "", LABEL,  0
    };
    *opts << trWidgets {
        rulezForm::scanList, -1, "WildCardFilters", TEXTEDIT,  ""
    };
    *opts << trWidgets {
        rulezForm::groupAddScan, _ADD_SCAN_RULE, "", GROUPBOX,  0
    };
    *opts << trWidgets {
        rulezForm::label1022_2, _ARCHIVES, "", CHECKBOX,  0
    };
    *opts << trWidgets {
        rulezForm::label1021_3, _IMAGES, "", CHECKBOX,  0
    };
    *opts << trWidgets {
        rulezForm::label1023, _MULTIMEDIA, "", CHECKBOX,  0
    };
}


void optionsRulez::setScanRulezToGUI()
{
    const QString st = rulezForm::scanList->toPlainText();

    // set the widgets
    for (int i = 0; i < PRESETS; i++) {
        detectTypeInc(st, i);
    }

    fillList();
}


void optionsRulez::detectTypeInc(const QString &st, int i)
{
    chk[i]->setChecked(rulesHoldPreset(st, ext[i]));
}


void optionsRulez::onInc()
{
    int pos = 0;

    for (; pos < PRESETS; pos++) {
        if (sender() == chk[pos]) {
            break;
        }
    }

    if (pos == PRESETS) {
        return;
    }

    rulezForm::scanList->setPlainText(applyRulePreset(rulezForm::scanList->toPlainText(), ext[pos], chk[pos]->isChecked()));
}

// true for include, false for exclude
void optionsRulez::onChangeLinks(bool incl)
{
    int action = rulezForm::comboBox2008->currentIndex();
    QString le = rulezForm::lineEdit356->text();
    QStringList rules;

    if (le == "" && action != 10) {
        MessageBox::exec(this, dialog->translate(_ERR), dialog->translate(_RULE_KEYWORDS), QMessageBox::Information);
        return;
    }

    if (!rulesForKeywords(action, incl, le, rules)) {
        MessageBox::exec(this, dialog->translate(_ERR), dialog->translate(_RULE_KEYWORDS) + "\n\n" + ruleExample(action),
                         QMessageBox::Information);
        return;
    }

    rulezForm::scanList->setPlainText(addRules(rulezForm::scanList->toPlainText(), rules));

    rulezForm::lineEdit356->setText("");
}


QString optionsRulez::ruleExample(int type) const
{
    static const int examples[] = { _RULE_EXAMPLE_0, _RULE_EXAMPLE_1, _RULE_EXAMPLE_2, _RULE_EXAMPLE_3,
                                    _RULE_EXAMPLE_4, _RULE_EXAMPLE_5, _RULE_EXAMPLE_6, _RULE_EXAMPLE_7,
                                    _RULE_EXAMPLE_8, _RULE_EXAMPLE_9, _RULE_EXAMPLE_10
                                  };

    if (type < 0 || type >= static_cast<int>(std::size(examples))) {
        return "";
    }

    return dialog->translate(_RULE_EXAMPLE) + " " + dialog->translate(examples[type]);
}


void optionsRulez::onRuleType(int type)
{
    rulezForm::labelExample->setText(ruleExample(type));
    // "All links" takes no keyword.
    rulezForm::lineEdit356->setEnabled(type != 10);
}


void optionsRulez::onExcludedLinks()
{
    onChangeLinks(false);
}


void optionsRulez::onIncludedLinks()
{
    onChangeLinks(true);
}
