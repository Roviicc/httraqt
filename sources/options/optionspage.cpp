// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Xavier Roche

#include <QAbstractButton>
#include <QCheckBox>
#include <QComboBox>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QMouseEvent>
#include <QRegularExpression>
#include <QVBoxLayout>

#include "includes/optionspage.h"
#include "includes/OptionsDialog.h"

using Theme::scaled;


// The first sentence of a tool tip is short enough to stand below the name. The tool tip keeps the rest.
static QString firstSentence(const QString &tip)
{
    static const QRegularExpression end("(?:\\.(?=\\s+\\p{Lu})|\u3002)");
    const QString line = tip.section('\n', 0, 0);
    const QRegularExpressionMatch m = end.match(line);
    return m.hasMatch() ? line.left(m.capturedEnd()) : line;
}


OptionRow::OptionRow(QWidget *parent, QLabel *name, QWidget *w) : SettingRow(parent, name), control(w), box(name == nullptr ? qobject_cast<QAbstractButton *>(w) : nullptr)
{
    control->installEventFilter(this);

    if (box != nullptr) {
        setSwitch(box);
        box->setProperty("switchOnly", true); // the row shows the text
        box->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
        nameLabel()->setAttribute(Qt::WA_TransparentForMouseEvents);
        helpLabel()->setAttribute(Qt::WA_TransparentForMouseEvents);
    } else {
        name->setBuddy(control);
        QLineEdit *edit = qobject_cast<QLineEdit *>(control);

        if (QComboBox *combo = qobject_cast<QComboBox *>(control)) {
            edit = combo->lineEdit();
        }

        if (edit != nullptr) {
            connect(edit, &QLineEdit::textChanged, this, [this] {
                if (helpLabel()->property("error").toBool()) {
                    refresh();
                }
            });
        }
    }
}


void OptionRow::refresh()
{
    if (box != nullptr) {
        nameLabel()->setText(box->text().remove('&'));
    }

    // The form's names end with a colon, which a row does without.
    if (nameLabel()->text().endsWith(':') || nameLabel()->text().endsWith(QChar(0xff1a))) {
        nameLabel()->setText(nameLabel()->text().chopped(1).trimmed());
    }

    setHelp(firstSentence(control->toolTip()));
    Theme::setTone(helpLabel(), Theme::TextSecondary);
    helpLabel()->setProperty("error", false);
    setFieldError(control, false);
    nameLabel()->setEnabled(control->isEnabled());
    helpLabel()->setEnabled(control->isEnabled());

    if (box == nullptr) {
        control->setAccessibleName(nameLabel()->text());
    }
}


void OptionRow::showError(const QString &text)
{
    setHelp(text);
    Theme::setTone(helpLabel(), Theme::Danger);
    helpLabel()->setProperty("error", true);
    setFieldError(control, true);
}


void OptionRow::indent()
{
    layout()->setContentsMargins(48, 10, 12, 10);
}


bool OptionRow::holds(const QString &what) const
{
    return nameLabel()->text().contains(what, Qt::CaseInsensitive) || control->toolTip().contains(what, Qt::CaseInsensitive);
}


bool OptionRow::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == control && (event->type() == QEvent::ToolTipChange || event->type() == QEvent::EnabledChange)) {
        refresh();
    }

    return SettingRow::eventFilter(watched, event);
}


void OptionRow::mouseReleaseEvent(QMouseEvent *event)
{
    if (box != nullptr && box->isEnabled() && event->button() == Qt::LeftButton && rect().contains(event->position().toPoint())) {
        box->click();
    }
}


OptionsPage::OptionsPage(QWidget *parent, Qt::WindowFlags fl)
    : QWidget(parent, fl), dialog(static_cast<OptionsDialog *>(parent)),
      opts(&this->dialog->_tabTextInfos)
{
}


void OptionsPage::startRows()
{
    delete layout();

    for (QWidget *w : findChildren<QWidget *>(Qt::FindDirectChildrenOnly)) {
        w->hide(); // the lines and frames that no card takes
    }

    column = new QVBoxLayout(this);
    column->setContentsMargins(0, 0, 0, 0);
    column->setSpacing(16);
    title = makeLabel(this, Theme::Title);
    title->setObjectName("pageTitle");
    column->addWidget(title);
}


void OptionsPage::setTitle(const QString &text)
{
    title->setText(text);
}


void OptionsPage::setHeadingSmall(bool small)
{
    Theme::setType(title, small ? Theme::BodyStrong : Theme::Title);
}


void OptionsPage::newCard()
{
    card = new RowCard(this);
    cards << qMakePair(card, QList<OptionRow *>());
    column->addWidget(card);
}


void OptionsPage::addBlock(QWidget *w)
{
    column->addWidget(w);
    w->show();
    blocks << w;
}


OptionRow *OptionsPage::addRow(QLabel *name, QWidget *control, int width, QLabel *unit)
{
    OptionRow *row = new OptionRow(card, name, control);

    if (QComboBox *combo = qobject_cast<QComboBox *>(control)) {
        combo->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
        combo->setMinimumContentsLength(4);
    }

    control->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    control->setMinimumWidth(0);
    control->setFixedWidth(scaled(width));

    if (unit != nullptr) {
        QWidget *both = new QWidget(row);
        QHBoxLayout *line = new QHBoxLayout(both);
        line->setContentsMargins(0, 0, 0, 0);
        line->setSpacing(8);
        control->setFixedWidth(scaled(width - 32));
        line->addWidget(control);
        line->addWidget(unit);
        unit->setFixedWidth(scaled(34));
        Theme::setType(unit, Theme::Body);
        Theme::setTone(unit, Theme::TextSecondary);
        control->show();
        unit->show();
        row->setControl(both);
    } else {
        row->setControl(control);
    }

    name->show();
    card->addRow(row);
    rows << row;
    cards.last().second << row;
    return row;
}


OptionRow *OptionsPage::addWideRow(QLabel *name, QWidget *control, QWidget *beside)
{
    OptionRow *row = new OptionRow(card, name, control);
    control->setSizePolicy(QSizePolicy::Expanding, control->sizePolicy().verticalPolicy());

    if (QComboBox *combo = qobject_cast<QComboBox *>(control)) {
        combo->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
        combo->setMinimumContentsLength(10);
    }

    if (beside != nullptr) {
        QWidget *both = new QWidget(row);
        QHBoxLayout *line = new QHBoxLayout(both);
        line->setContentsMargins(0, 4, 0, 2);
        line->setSpacing(8);
        line->addWidget(control, 1);
        line->addWidget(beside);
        control->show();
        beside->show();
        row->setControl(both, true);
    } else {
        row->setControl(control, true);
    }

    name->show();
    card->addRow(row);
    rows << row;
    cards.last().second << row;
    return row;
}


OptionRow *OptionsPage::addSwitch(QCheckBox *box)
{
    OptionRow *row = new OptionRow(card, nullptr, box);
    row->setControl(box);
    card->addRow(row);
    rows << row;
    cards.last().second << row;
    return row;
}


void OptionsPage::refreshRows()
{
    for (OptionRow *row : std::as_const(rows)) {
        row->refresh();
    }
}


OptionRow *OptionsPage::rowOf(const QWidget *w) const
{
    for (OptionRow *row : rows) {
        if (row->controlWidget() == w || row->controlWidget()->isAncestorOf(w)) {
            return row;
        }
    }

    return nullptr;
}


int OptionsPage::search(const QString &what)
{
    int found = 0;

    for (const auto &c : std::as_const(cards)) {
        int here = 0;

        for (OptionRow *row : c.second) {
            const bool on = what.isEmpty() || row->holds(what);
            row->setVisible(on);
            here += on;
        }

        c.first->updateLines();
        c.first->setVisible(here > 0 || what.isEmpty());
        found += here;
    }

    for (QWidget *w : std::as_const(blocks)) {
        w->setVisible(what.isEmpty() || w->property("everySearch").toBool());
    }

    return found;
}
