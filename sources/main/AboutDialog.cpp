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
#include <QLabel>
#include <QPainter>
#include <QUrl>
#include <QVBoxLayout>
#include <QDialog>
#include <QPushButton>
#include <QString>
#include <QWidget>

#include "includes/httraqt.h"
#include "includes/AboutDialog.h"
#include "includes/engineinfo.h"
#include "includes/fitscreen.h"
#include "includes/icons.h"
#include "includes/uikit.h"
#include "version.h"


AboutDialog::AboutDialog(QWidget *parent, Qt::WindowFlags fl)
    : QDialog(parent, fl)
{
    setObjectName("AboutDialog");
    this->mainWindow = static_cast<HTTraQt*>(parent);
    using Theme::scaled;

    QVBoxLayout *all = new QVBoxLayout(this);
    all->setSpacing(16);
    QHBoxLayout *head = new QHBoxLayout;
    head->setSpacing(12);
    label_2 = new QLabel(this);
    label_2->setObjectName("label_2");
    const int side = scaled(48);
    QPixmap mark(QSize(side, side) * devicePixelRatio());
    mark.setDevicePixelRatio(devicePixelRatio());
    mark.fill(Qt::transparent);
    QPainter p(&mark);
    paintBox(&p, QRectF(0, 0, side, side), 12, Theme::color(Theme::Accent), Qt::transparent, 0);
    Icons::paint(&p, "globe", QRectF(side / 4.0, side / 4.0, side / 2.0, side / 2.0), Theme::color(Theme::OnAccent));
    p.end();
    label_2->setPixmap(mark);
    this->mainWindow->linkBanner(label_2);
    head->addWidget(label_2);
    QVBoxLayout *names = new QVBoxLayout;
    names->setSpacing(2);
    name = makeLabel(this, Theme::Heading);
    author = makeLabel(this, Theme::Small, Theme::TextSecondary);
    names->addStretch(1);
    names->addWidget(name);
    names->addWidget(author);
    names->addStretch(1);
    head->addLayout(names, 1);
    all->addLayout(head);

    RowCard *versions = new RowCard(this);
    programVersion = makeLabel(this, Theme::BodyStrong);
    engineVersion = makeLabel(this, Theme::BodyStrong);
    engineName = makeLabel(this, Theme::Body);

    for (QLabel *value : {programVersion, engineVersion}) {
        value->setTextInteractionFlags(Qt::TextSelectableByMouse);
        SettingRow *row = new SettingRow(versions, value == engineVersion ? engineName : nullptr);
        row->nameLabel()->setText(PROGRAM_NAME);
        Theme::setType(row->nameLabel(), Theme::Body);
        row->setControl(value);
        versions->addRow(row);
    }

    all->addWidget(versions);
    label = makeLabel(this, Theme::Small, Theme::TextSecondary);
    label->setObjectName("label");
    label->setTextFormat(Qt::RichText);
    label->setTextInteractionFlags(Qt::TextBrowserInteraction);
    label->setOpenExternalLinks(true);
    all->addWidget(label);
    label_3 = makeLabel(this, Theme::Small, Theme::TextSecondary);
    label_3->setObjectName("label_3");
    label_3->setTextFormat(Qt::RichText);
    label_3->setTextInteractionFlags(Qt::TextBrowserInteraction);
    label_3->setOpenExternalLinks(true);
    all->addWidget(label_3);
    pushButton = makeButton(this, ButtonKind::Primary);
    pushButton->setObjectName("pushButton");
    setButtonLarge(pushButton);
    all->addWidget(pushButton, 0, Qt::AlignRight);
    connect(pushButton, &QPushButton::clicked, this, &AboutDialog::reject);

    translateDialog();
    setMinimumWidth(scaled(440));
    fitScrollArea(wrapInScrollArea(label));
}


void AboutDialog::translateDialog()
{
    setWindowTitle(translate(L_K2));
    pushButton->setText(translate(_CLOSE));
    name->setText(QString(PROGRAM_FULL_NAME).section(" v.", 0, 0));
    author->setText(translate(_QT_CREDITS));
    programVersion->setText(HTTQTVERSION);
    engineName->setText(translate(_UI_ENGINE));
    engineVersion->setText(engineVersionText(hts_version(), hts_is_available()));

    QString text = translate(_NOTIFY).trimmed().replace("\n", "<br>") + "<br><br>" + translate(_VISITPAGE);
    text += "<br>HTTrack <a href=\"" + QString(HTTRACK_STR) + "\">" + QString(HTTRACK_STR) + "</a>";
    text += "<br>HTTraQt <a href=\"" + QString(HTTRAQT_STR) + "\">" + QString(HTTRAQT_STR) + "</a>";
    label->setText(text);

    label_3->setText("<b>" + translate(_HOW_THANK) + "</b><br>"
                     "- " + translate(_SHARE_LINK) + "<br>"
                     "- " + translate(_REPORT_BUG) + "<br>"
                     "- " + translate(_MAKE_DONATE) + "<br>"
                     "- " + translate(_MAKE_TRANSLATION));
}
