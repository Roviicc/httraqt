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


#include <QDialog>
#include <QGridLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QWidget>
#include "includes/httraqt.h"
#include "includes/InsertUrlDialog.h"
#include "includes/fitscreen.h"
#include "includes/uikit.h"


InsertUrlDialog::InsertUrlDialog(QWidget *parent)
    : QDialog(parent)
{
    setObjectName("InsertUrlDialog");
    this->mainWindow = static_cast<HTTraQt*>(parent);

    label1234 = new QLineEdit(this);
    label1233 = new QLineEdit(this);
    label1232 = new QLineEdit(this);
    label1232->setEchoMode(QLineEdit::Password);
    urlName = makeLabel(this, Theme::BodyStrong);
    error = makeLabel(this, Theme::Small, Theme::Danger, true);
    error->setObjectName("urlError");
    error->hide();
    loginTitle = makeLabel(this, Theme::Small, Theme::TextSecondary);
    loginName = makeLabel(this, Theme::BodyStrong);
    passName = makeLabel(this, Theme::BodyStrong);
    urlName->setBuddy(label1234);
    loginName->setBuddy(label1233);
    passName->setBuddy(label1232);
    label2 = makeButton(this);
    label1 = makeButton(this, ButtonKind::Primary);
    label1->setDefault(true);

    const QList<QPair<QWidget *, const char *> > names = {{urlName, "urlName"}, {label1234, "label1234"}, {label1233, "label1233"}, {label1232, "label1232"},
        {label1, "label1"}, {label2, "label2"}
    };

    for (const QPair<QWidget *, const char *> &n : names) {
        n.first->setObjectName(n.second);
    }

    QGridLayout *grid = new QGridLayout(this);
    grid->setHorizontalSpacing(16);
    grid->setVerticalSpacing(6);
    grid->addWidget(urlName, 0, 0, 1, 2);
    grid->addWidget(label1234, 1, 0, 1, 2);
    grid->addWidget(error, 2, 0, 1, 2);
    grid->setRowMinimumHeight(3, 6);
    grid->addWidget(loginTitle, 4, 0, 1, 2);
    grid->addWidget(loginName, 5, 0);
    grid->addWidget(passName, 5, 1);
    grid->addWidget(label1233, 6, 0);
    grid->addWidget(label1232, 6, 1);
    grid->setRowMinimumHeight(7, 8);
    grid->setRowStretch(7, 1);
    QHBoxLayout *buttons = new QHBoxLayout;
    buttons->setSpacing(8);
    buttons->addStretch(1);

    for (QPushButton *b : {label2, label1}) {
        setButtonLarge(b);
        buttons->addWidget(b);
    }

    grid->addLayout(buttons, 8, 0, 1, 2);

    connect(label1234, &QLineEdit::textEdited, this, [this] {
        showError(QString());
    });
    connect(label2, &QPushButton::clicked, this, &InsertUrlDialog::close);
    connect(label1, &QPushButton::clicked, this, &InsertUrlDialog::onOk);

    translateDialog();
    setMinimumWidth(Theme::scaled(480));
    fitWindow(this);
}


// A name above its field needs no colon.
static QString withoutColon(QString text)
{
    return text.endsWith(':') ? text.chopped(1).trimmed() : text;
}


void InsertUrlDialog::translateDialog()
{
    setWindowTitle(translate(_INSERTURL));
    urlName->setText(withoutColon(translate(_URLADR)));
    loginTitle->setText(translate(_AUTH));
    loginName->setText(withoutColon(translate(_LOGIN)));
    passName->setText(withoutColon(translate(_PASS)));
    label2->setText(translate(_CANCEL));
    label1->setText(translate(_OK));
    label1234->setPlaceholderText("http://"); // what an address without a scheme gets
    label1234->setToolTip(translate(_URL_ADDR_TIP));
    label1233->setToolTip(translate(_LOGIN_TIP));
    label1232->setToolTip(translate(_PASS_TIP));
}


void InsertUrlDialog::showError(const QString &text)
{
    setFieldError(label1234, !text.isEmpty());
    error->setText(text);
    error->setVisible(!text.isEmpty());
    label1234->setAccessibleDescription(text);
}


void InsertUrlDialog::onOk()
{
    m_urllogin = label1233->text();
    m_urlpass = label1232->text();
    m_urladr = label1234->text().trimmed();

    if (m_urladr.contains(' ')) {
        showError(translate(_WRONGURLS) + " " + translate(_UI_NO_SPACES));
        label1234->setFocus();
        return;
    }

    // The caller adds "http://", so drop a typed copy.
    if (m_urladr.startsWith("http://")) {
        m_urladr = m_urladr.mid(7);
    }

    accept();
}
