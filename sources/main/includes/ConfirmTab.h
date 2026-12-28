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

#ifndef CONFIRMWIDGET_H
#define CONFIRMWIDGET_H

#include <QCheckBox>
#include <QComboBox>
#include <QLabel>
#include <QPushButton>
#include <QWidget>

#include "httraqt.h"

class HTTraQt;
class QLineEdit;
class QTimer;
class RowCard;
class SettingRow;

class ConfirmTab: public QWidget, public cTranslator
{
        Q_OBJECT
    public:
        ConfirmTab(QWidget *parent = 0, Qt::WindowFlags fl = Qt::WindowType::Widget);
        void translateTab();
        /// Returns "-#u<seconds>" when On hold is on and HH holds a value, else an empty string.
        QString scheduleArgument() const;
        void clearSchedule();
        /// Adds the rows for the start time to @p card.
        void addRows(RowCard *card);
        /// Returns the start time as "02:00", or "" when the mirror starts at once.
        QString startTime() const;

        QCheckBox *holdSwitch;
        QLineEdit *labelHH;
        QLineEdit *labelMM;
        QLineEdit *labelSS;

    signals:
        void scheduleChanged();

    private:
        /// Says how long the wait will be.
        void updateWait();
        SettingRow *holdRow;
        SettingRow *timeRow;
        QLabel *wait;
        QTimer *clock;
        HTTraQt* mainWindow;
};

#endif
