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
#include <QGridLayout>
#include "includes/OptionsDialog.h"
#include "includes/optionsmime.h"
#include "../main/includes/httraqt.h"
#include "../main/includes/icons.h"

optionsMime::optionsMime(QWidget* parent, Qt::WindowFlags fl)
    : OptionsPage(parent, fl), Ui::mimeForm()
{
    setupUi(this);

    ident << mimeForm::ident01 << mimeForm::ident02 << mimeForm::ident03 << mimeForm::ident04 << mimeForm::ident05 << mimeForm::ident06 << mimeForm::ident07 << mimeForm::ident08;
    mime << mimeForm::mime01 << mimeForm::mime02 << mimeForm::mime03 << mimeForm::mime04 << mimeForm::mime05 << mimeForm::mime06 << mimeForm::mime07 << mimeForm::mime08;

    // WinHTTrack presets, after an empty entry so a saved empty row loads without adding one.
    const QStringList extensions = {"", "php", "cgi", "asp", "php3", "php4", "php2", "jsp", "pl", "cfm", "php,php3,asp", "asp,exe", "pl,cgi", "php3,php,php4,php2,cgi,asp,jsp,pl,cfm"};
    const QStringList mimeTypes = {"", "text/html", "text/text", "image/gif", "image/jpeg", "image/png", "application/x-zip", "application/x-tar.gz", "application/x-rar", "application/x-mp3", "application/x-mov", "application/octet-stream"};

    for (int i = 0; i < ident.size(); i++) {
        ident[i]->setEditable(true);
        ident[i]->insertItems(0, extensions);
        mime[i]->setEditable(true);
        mime[i]->insertItems(0, mimeTypes);
        // WinHTTrack does not complete, and completion would turn a typed "js" into "jsp".
        ident[i]->setCompleter(nullptr);
        mime[i]->setCompleter(nullptr);
        ident[i]->setToolTip(this->dialog->translate(_FILE_TYPE_TIP));
        mime[i]->setToolTip(this->dialog->translate(_MIME_TYPE_TIP));
    }

    initTextPoints();
    arrange();
}


void optionsMime::arrange()
{
    using F = Ui::mimeForm;
    startRows();
    QLabel *help = makeLabel(this, Theme::Body, Theme::TextSecondary, true);
    help->setText(this->dialog->translate(_UI_MIME_HELP));
    addBlock(help);
    newCard();
    Card *box = card;
    QWidget *table = new QWidget(box);
    QGridLayout *grid = new QGridLayout(table);
    grid->setContentsMargins(16, 12, 12, 12);
    grid->setHorizontalSpacing(12);
    grid->setVerticalSpacing(8);
    grid->setColumnStretch(0, 1);
    grid->setColumnStretch(1, 1);

    for (QLabel *name : {F::label1294, F::label1295}) {
        Theme::setType(name, Theme::Small);
        Theme::setTone(name, Theme::TextSecondary);
        grid->addWidget(name, 0, name == F::label1294 ? 0 : 1);
        name->show();
    }

    for (int i = 0; i < ident.size(); i++) {
        QPushButton *remove = makeButton(table, ButtonKind::IconOnly, "trash");
        remove->setToolTip(this->dialog->translate(_UI_REMOVE));
        remove->setAccessibleName(this->dialog->translate(_UI_REMOVE));

        if (!Icons::has("trash")) {
            remove->setText(QString(QChar(0x00d7)));
        }

        removers << remove;
        grid->addWidget(ident[i], i + 1, 0);
        grid->addWidget(mime[i], i + 1, 1);
        grid->addWidget(remove, i + 1, 2);

        for (QComboBox *field : {ident[i], mime[i]}) {
            field->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
            field->setMinimumContentsLength(10);
            field->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
            connect(field, &QComboBox::editTextChanged, this, &optionsMime::showUsedRows);
        }

        ident[i]->setAccessibleName(this->dialog->translate(_FILE_TYPE_TIP));
        mime[i]->setAccessibleName(this->dialog->translate(_MIME_TYPE_TIP));
        connect(remove, &QPushButton::clicked, this, [this, i] {
            opened[i] = false;
            ident[i]->setEditText(QString());
            mime[i]->setEditText(QString());
            showUsedRows();
            addButton->setFocus();
        });
    }

    card->addRow(table);
    QWidget *line = new QWidget(this);
    QHBoxLayout *left = new QHBoxLayout(line);
    left->setContentsMargins(0, 0, 0, 0);
    addButton = makeButton(line, ButtonKind::Outline, "plus");
    addButton->setObjectName("addAssociation");
    addButton->setText(this->dialog->translate(_UI_ADD_ASSOCIATION));
    left->addWidget(addButton);
    left->addStretch(1);
    addBlock(line);
    connect(addButton, &QPushButton::clicked, this, [this] {
        for (int i = 0; i < ident.size(); i++) {
            if (!opened[i] && ident[i]->currentText().isEmpty() && mime[i]->currentText().isEmpty()) {
                opened[i] = true;
                showUsedRows();
                ident[i]->setFocus();
                return;
            }
        }
    });
    showUsedRows();
}


// The engine takes eight pairs. The empty ones stay hidden until the user adds one.
void optionsMime::showUsedRows()
{
    int used = 0;

    for (int i = 0; i < ident.size(); i++) {
        const bool on = opened[i] || !ident[i]->currentText().isEmpty() || !mime[i]->currentText().isEmpty();
        opened[i] = on; // a row that the user empties by typing stays
        used += on;

        for (QWidget *w : {static_cast<QWidget *>(ident[i]), static_cast<QWidget *>(mime[i]), static_cast<QWidget *>(removers[i])}) {
            w->setVisible(on);
        }
    }

    card->setVisible(used > 0);
    addButton->setEnabled(used < ident.size() && isEnabled());
}


int optionsMime::search(const QString &what)
{
    OptionsPage::search(what);
    const bool found = what.isEmpty() || mimeForm::label1294->text().contains(what, Qt::CaseInsensitive)
                       || mimeForm::label1295->text().contains(what, Qt::CaseInsensitive);
    card->setVisible(found);

    if (found) {
        showUsedRows();
    }

    addButton->parentWidget()->setVisible(found);
    return found && !what.isEmpty() ? 1 : 0;
}


void optionsMime::initTextPoints()
{
    *opts << trWidgets {
        mimeForm::groupBox_3, _MIME_ASSOC, "", GROUPBOX,  0
    };
    *opts << trWidgets {
        mimeForm::label1294, _FILE_TYPES, "", LABEL,  0
    };
    *opts << trWidgets {
        mimeForm::label1295, _MIME_ID, "", LABEL,  0
    };

    for (int i = 0; i < 8; i++) {
        *opts << trWidgets {
            ident[i], -1, QString::asprintf("MIMEDefsExt%d", (i + 1)), COMBOBOX, ""
        };
        *opts << trWidgets {
            mime[i], -1, QString::asprintf("MIMEDefsMime%d", (i + 1)), COMBOBOX, ""
        };
    }
}
