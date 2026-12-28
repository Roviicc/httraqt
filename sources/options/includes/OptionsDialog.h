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

#include <array>
#include <QWidget>
#include <QString>
#include <QVariant>

#ifndef OPTIONS_H
#define OPTIONS_H

struct trWidgets {
    QWidget*  wg;
    short     idTr; // for translations
    QString   idString;
    short     wtype; // EDITLINE, TEXTEDIT, TEXTLINES, CHECKBOX, LABEL, RADIO, COMBOBOX
    //     short     opttype; // bool, num or string
    //     short     dummy;
    QVariant  value; // value or wrap length for GUI
};

#endif

#ifndef OPTIONSDIALOG_H
#define OPTIONSDIALOG_H

#include "../../main/includes/httraqt.h"
#include "../../main/includes/options.h"

#include "optionslinks.h"
#include "optionslimits.h"
#include "optionsproxy.h"
#include "optionsbuild.h"
#include "optionsrulez.h"
#include "optionsexperts.h"
#include "optionslog.h"
#include "optionsspider.h"
#include "optionsbrowser.h"
#include "optionsflow.h"
#include "optionsmime.h"

#define OPTION_SITES 11

// #define NOWRAP   -1

#define CHECKBOX 0
#define LABEL    1
#define GROUPBOX 2
#define RADIO    4
#define COMBOBOX 5
#define BUTTON   6
#define EDITLINE 7
#define TEXTEDIT 8
#define TEXTLINES 9 // a QPlainTextEdit that keeps its line breaks


class optionsBuild;
class optionsBrowser;
class optionsFlow;
class optionsLimits;
class optionsLinks;
class optionsProxy;
class optionsRulez;
class optionsExperts;
class optionsLog;
class optionsSpider;
class optionsMime;


class QLabel;
class QPushButton;
class QScrollArea;
class QTabBar;
class QTimer;
class SettingsFrame;

class OptionsDialog: public QDialog, public cTranslator, public cOptions
{
        Q_OBJECT
    public:
        OptionsDialog(QWidget * parent = 0, Qt::WindowFlags f = Qt::WindowType::Widget);
        ~OptionsDialog();

        void setToGUI();
        void getFromGUI();
        void initOptionsDialog();
        /// Opens the page @p n of the list.
        void showPage(int n);
        /// How many options of the project differ from HTTrack's defaults?
        static int changedOptions(const QString &uiLanguages);

        /// The pages by number, in WinHTTrack's tab order.
        enum PageNumber { ProxyPage, RulesPage, LimitsPage };

    private slots:
        void onHelp();
        void onOk();
        void onSaveDefOptions();
        void switchPages(int n);
        void search(const QString &what);

    private:
        /// Counts the changed options of each page beside its name.
        void countChanges();
        /// How many of the options of page @p n differ from their default?
        static int changedOn(int n, const QString &uiLanguages);
        // Greys every input a running mirror does not receive.
        void greyNonLivePages();
        // Shows the first number field that cannot be saved, with an error, and tells whether there was one.
        bool numberRefused();
        // Shows and selects @p field on @p page with error @p message, unless the Scan Rules page keeps the focus.
        void showRefused(QWidget *page, QWidget *field, int message);
        // Shows the Host aliases box with an error if the engine would drop a rule of it, and tells whether it did.
        bool aliasesRefused();
        // During a mirror, does the rule box hold rules the mirror would refuse? Then shows why on the Scan Rules page.
        bool liveRulesRefused();
        int shownPage = -1; ///< the page switchPages() last showed

        QString rulesAtOpen; ///< the rule box as saved when the dialog opened, to judge a live edit

        optionsBuild*   pBuild;
        optionsBrowser* pBrowser;
        optionsFlow*    pFlow;
        optionsLimits*  pLimits;
        optionsLinks*   pLinks;
        optionsProxy*   pProxy;
        optionsRulez*   pRulez;
        optionsExperts* pExperts;
        optionsLog*     pLog;
        optionsSpider*  pSpider;
        optionsMime*    pMime;

        // max OPTION_SITES
        std::array<OptionsPage *, OPTION_SITES> pages;
        SettingsFrame  *frame;
        QTabBar        *tabBar;     ///< hidden, holds the number of the page
        QLabel         *foundLabel; ///< how many options a search found
        QPushButton    *pushDefault;
        QPushButton    *buttonHelp;
        QPushButton    *buttonCancel;
        QPushButton    *buttonOk;
        QTimer         *countTimer;
        static int      headers[OPTION_SITES];

        QString         helpText;

    public:
        QVector<trWidgets> _tabTextInfos;
        HTTraQt*        mainWindow;
};

#endif
