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

#include "includes/httraqt.h"
#include "includes/ConfirmTab.h"
#include "includes/uikit.h"

#include <QCheckBox>
#include <QDateTime>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QRegularExpressionValidator>
#include <QTimer>
#include <QVBoxLayout>

ConfirmTab::ConfirmTab(QWidget *parent, Qt::WindowFlags fl) : QWidget(parent, fl)
{
    this->mainWindow = static_cast<HTTraQt*>(parent);
    setObjectName("ConfirmTab");
    QVBoxLayout *column = new QVBoxLayout(this);
    column->setContentsMargins(0, 0, 0, 0);
    column->setSpacing(0);

    holdSwitch = new QCheckBox(this);
    holdSwitch->setObjectName("holdSwitch");
    setSwitch(holdSwitch);
    holdSwitch->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    holdRow = new SettingRow(this);
    holdRow->setControl(holdSwitch);
    column->addWidget(holdRow);
    column->addWidget(new Hairline(this));

    timeRow = new SettingRow(this);
    QWidget *time = new QWidget(this);
    QVBoxLayout *timeColumn = new QVBoxLayout(time);
    timeColumn->setContentsMargins(0, 0, 0, 0);
    timeColumn->setSpacing(6);
    QHBoxLayout *fields = new QHBoxLayout;
    fields->setSpacing(6);
    labelHH = new QLineEdit(time);
    labelMM = new QLineEdit(time);
    labelSS = new QLineEdit(time);
    labelHH->setObjectName("labelHH");
    labelMM->setObjectName("labelMM");
    labelSS->setObjectName("labelSS");

    for (QLineEdit *field : {labelHH, labelMM, labelSS}) {
        field->setMaxLength(2);
        field->setValidator(new QRegularExpressionValidator(QRegularExpression("[0-9]*"), field));
        field->setAlignment(Qt::AlignCenter);
        field->setFixedWidth(Theme::scaled(44));

        if (field != labelHH) {
            fields->addWidget(makeLabel(time, Theme::Body, Theme::TextSecondary));
            static_cast<QLabel *>(fields->itemAt(fields->count() - 1)->widget())->setText(":");
        }

        fields->addWidget(field);
        connect(field, &QLineEdit::textChanged, this, [this] {
            updateWait();
            emit scheduleChanged();
        });
    }

    fields->addStretch(1);
    timeColumn->addLayout(fields);
    wait = makeLabel(time, Theme::Small, Theme::TextSecondary);
    timeColumn->addWidget(wait);
    timeRow->setControl(time);
    column->addWidget(timeRow);
    timeRow->hide();
    column->itemAt(1)->widget()->hide();

    connect(labelHH, &QLineEdit::textChanged, this, [this](const QString & hour) {
        if (!hour.isEmpty()) {
            holdSwitch->setChecked(true);
        }
    });
    connect(holdSwitch, &QCheckBox::toggled, this, [this, column](bool on) {
        column->itemAt(1)->widget()->setVisible(on);
        timeRow->setVisible(on);

        // An empty hour would start at once, so begin with a time that can be read and changed.
        if (on && labelHH->text().isEmpty()) {
            labelHH->setText("02");
            labelMM->setText("00");
            labelSS->setText("00");
        }

        updateWait();
        emit scheduleChanged();
    });

    clock = new QTimer(this);
    clock->setInterval(20000);
    connect(clock, &QTimer::timeout, this, &ConfirmTab::updateWait);
    clock->start();
}


void ConfirmTab::addRows(RowCard *card)
{
    card->addRow(this);
}


QString ConfirmTab::scheduleArgument() const
{
    if (!holdSwitch->isChecked() || labelHH->text().isEmpty()) {
        return QString();
    }

    const int hh = qBound(0, labelHH->text().toInt(), 23);
    const int mm = qBound(0, labelMM->text().toInt(), 59);
    const int ss = qBound(0, labelSS->text().toInt(), 59);
    return "-#u" + QString::number(hh * 3600 + mm * 60 + ss);
}


QString ConfirmTab::startTime() const
{
    const QString arg = scheduleArgument();

    if (arg.isEmpty()) {
        return QString();
    }

    const QTime at = QTime(0, 0).addSecs(arg.mid(3).toInt());
    return at.toString(at.second() == 0 ? "HH:mm" : "HH:mm:ss");
}


void ConfirmTab::updateWait()
{
    const QString arg = scheduleArgument();

    if (arg.isEmpty()) {
        wait->setText(QString());
        return;
    }

    const int now = QTime(0, 0).secsTo(QTime::currentTime());
    int left = arg.mid(3).toInt() - now;
    const bool tomorrow = left <= 0;

    if (tomorrow) {
        left += 24 * 3600;
    }

    const int minutes = (left + 59) / 60;
    wait->setText(translate(tomorrow ? _UI_STARTS_TOMORROW : _UI_STARTS_TODAY).arg(startTime()).arg(minutes / 60).arg(minutes % 60));
}


void ConfirmTab::clearSchedule()
{
    labelHH->clear();
    labelMM->clear();
    labelSS->clear();
    holdSwitch->setChecked(false);
}


void ConfirmTab::translateTab()
{
    holdRow->nameLabel()->setText(translate(_ON_HOLD));
    holdRow->setHelp(translate(_SCHEDULE_TIP));
    holdSwitch->setAccessibleName(translate(_ON_HOLD));
    timeRow->nameLabel()->setText(translate(_TR_SHED));
    labelHH->setToolTip(translate(_SCHEDULE_TIP));
    labelMM->setToolTip(translate(_SCHEDULE_TIP));
    labelSS->setToolTip(translate(_SCHEDULE_TIP));
    updateWait();
}
