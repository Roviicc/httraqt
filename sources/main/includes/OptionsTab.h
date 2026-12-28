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

#ifndef MAINOPTIONS_H
#define MAINOPTIONS_H

#include <QComboBox>
#include <QLabel>
#include <QPushButton>
#include <QTextEdit>
#include <QString>
#include <QWidget>

#include "httraqt.h"


class Banner;
class Chip;
class HTTraQt;
class SettingRow;

class OptionsTab: public QWidget, public cTranslator
{
        Q_OBJECT
    public:
        /// Shows the button if there is a backend, and enables it if a login can start. Otherwise its tooltip says why.
        void updateLoginButton();
        OptionsTab(QWidget *parent = 0, Qt::WindowFlags fl = Qt::WindowType::Widget);
        bool testIt();
        void translateTab();
        void updateLastAction();
        /// Returns the URL list file path with surrounding spaces removed, as it is stored and read.
        QString urlListFile() const;
        void setUrlListFile(const QString &path);
        /// Marks the lines that are not web addresses, and returns the number of the first one, or 0.
        int checkAddresses();
        /// Does the page hold an address or a list of them?
        bool hasAddresses() const;
        /// Shows how many options differ from HTTrack's defaults.
        void updateOptionCount();
        /// Shows how many cookies the login that waits to be saved holds. 0 hides it.
        void showLoginCookies(int cookies);
        /// Appends @p urls to the URL box, one per line, starting on a new line.
        void appendUrls(const QStringList &urls);

        QLabel *label03;      ///< names the URL box
        QTextEdit *textEdit;  ///< the URL box
        QLabel *label03_2;    ///< says what the URL box takes for the chosen action
        QPushButton *label04; ///< adds a URL
        QPushButton *label05_2; ///< pastes the clipboard
        QPushButton *label12; ///< picks a URL list file
        QLabel *label1286;    ///< holds the path of the URL list file, never shown
        QLabel *label02;      ///< names the action box
        QComboBox *comboAction;
        QPushButton *label01; ///< opens the options
        QPushButton *loginButton;
        Banner *banner;       ///< says that the project exists

    signals:
        /// The user changed what the page holds.
        void edited();

    protected:
        void changeEvent(QEvent *event) override;

    private slots:
        void onSetOptions();
        void onURLList();
        void showHelp();
        void onGetClipboard();
        void onAddURL();
        QString getAndTestUrlString(const QString st);

    public:
        int comb01;
        static int hl01[7];

    private:
        /// Shows a chip for the list file, or hides it.
        void updateChips();
        /// Opens the browser window for the address on the cursor's line.
        void browserLogin();
        bool loginOpen = false;  ///< a login window of the URL box is open
        /// Keeps one line of the URL box visible at the current font.
        void fitUrlBoxMinimum();
        HTTraQt* mainWindow;
        Chip *listChip;
        Chip *loginChip;
        SettingRow *optionsRow;
        int loginCookies = 0;
};

#endif
