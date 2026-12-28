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

#ifndef INSERTURL_H
#define INSERTURL_H

#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include "httraqt.h"


class HTTraQt;

class InsertUrlDialog: public QDialog, public cTranslator
{
        Q_OBJECT
    public:
        InsertUrlDialog(QWidget *parent = 0);

    public slots:
        void onOk();
        void translateDialog();

    public:
        QLineEdit *label1234; ///< the address
        QLineEdit *label1233; ///< the login
        QLineEdit *label1232; ///< the password
        QPushButton *label1;  ///< OK
        QPushButton *label2;  ///< Cancel
        QString m_urllogin;
        QString m_urlpass;
        QString m_urladr;

    private:
        /// Shows @p text in red below the address, or nothing for "".
        void showError(const QString &text);
        HTTraQt* mainWindow;
        QLabel *urlName;
        QLabel *error;
        QLabel *loginTitle;
        QLabel *loginName;
        QLabel *passName;
};

#endif
