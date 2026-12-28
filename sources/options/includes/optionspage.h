// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Xavier Roche

#ifndef OPTIONSPAGE_H
#define OPTIONSPAGE_H

#include <functional>
#include <QList>
#include <QVector>
#include <QWidget>

#include "../../main/includes/uikit.h"

class OptionsDialog;
class QAbstractButton;
class QCheckBox;
class QComboBox;
class QVBoxLayout;
struct trWidgets;

/// One option: its name, a short help taken from the control's tool tip, and the control.
class OptionRow : public SettingRow
{
        Q_OBJECT

    public:
        /// @p name is the option's own label, or nullptr for a check box, which then shows as a switch.
        OptionRow(QWidget *parent, QLabel *name, QWidget *control);
        /// Takes the name, the help and the greyed state from the control again.
        void refresh();
        /// Shows @p text in place of the help until the next refresh, or until the field changes.
        void showError(const QString &text);
        /// Moves the row to the right, because it belongs to the row above.
        void indent();
        /// Does the name or the help hold @p what?
        bool holds(const QString &what) const;
        QWidget *controlWidget() const { return control; }

    protected:
        bool eventFilter(QObject *watched, QEvent *event) override;
        void mouseReleaseEvent(QMouseEvent *event) override;

    private:
        QWidget *control;
        QAbstractButton *box; ///< the control when it is a check box
};

// Base of the options dialog pages. The forms make the controls, and startRows() with the calls
// after it puts them in cards, one row for each option.
class OptionsPage : public QWidget
{
        Q_OBJECT

    public:
        /// @p parent must be the OptionsDialog that owns the page.
        OptionsPage(QWidget *parent, Qt::WindowFlags fl);

        void setTitle(const QString &text);
        /// A search shows several pages below each other, each with a small heading.
        void setHeadingSmall(bool small);
        void refreshRows();
        /// Shows only the options that hold @p what, or all for "". Returns how many there are.
        virtual int search(const QString &what);
        /// The row of the control @p w, or nullptr.
        OptionRow *rowOf(const QWidget *w) const;

    protected:
        /// Takes the controls out of the form's layout. The rows go into the cards that follow.
        void startRows();
        void newCard();
        /// Adds @p control at the right of its name @p name. @p width is in pixels of the design.
        OptionRow *addRow(QLabel *name, QWidget *control, int width = 160, QLabel *unit = nullptr);
        /// Adds @p control below its name, across the card.
        OptionRow *addWideRow(QLabel *name, QWidget *control, QWidget *beside = nullptr);
        OptionRow *addSwitch(QCheckBox *box);
        /// Adds @p w between the cards.
        void addBlock(QWidget *w);

        OptionsDialog *dialog;
        QVector<trWidgets> *opts; // the dialog's list of translated and saved widgets
        RowCard *card = nullptr;

    private:
        QVBoxLayout *column = nullptr;
        QLabel *title = nullptr;
        QList<OptionRow *> rows;
        QList<QPair<RowCard *, QList<OptionRow *> > > cards;
        QList<QWidget *> blocks;
};

#endif
