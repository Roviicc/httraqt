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


#ifndef FINWIDGET_H
#define FINWIDGET_H

#include <QLabel>
#include <QPushButton>
#include <optional>
#include <QWidget>

#include "httraqt.h"
#include "LogView.h"
#include "mirrorend.h"
#include "mirrorlist.h"


class HTTraQt;
class MirrorHead;
class QTabWidget;

class FinalTab: public QWidget, public cTranslator
{
        Q_OBJECT
    public:
        FinalTab(QWidget *parent = 0, Qt::WindowFlags fl = Qt::WindowType::Widget);
        /// Shows a mirror that ran before, from its saved log.
        void showPast(const MirrorInfo &mirror);

        MirrorHead *head;
        QTabWidget *logTabs;      ///< borrows the log pages of ProgressTab
        QLabel *label1176;        ///< says more about how the mirror ended
        QPushButton *label4;      ///< opens the copy in the browser
        QPushButton *continueButton;
        QPushButton *limitsButton;
        QPushButton *againButton;
        QPushButton *modifyButton;
        QPushButton *folderButton;
        QPushButton *updateButton;

    public slots:
        void translateTab(void);
        void showEndState(MirrorEnd end, const QString &message = QString(), const QString &reason = QString());
    public:
        /// How did the last mirror end? Unset until one ends.
        std::optional<MirrorEnd> lastEnd() const
        {
            return endState;
        }

    private slots:
        void onBrowseLocalWebsite();

    private:
        /// Copies the numbers of the mirror that just ended into the head.
        void showNumbers();
        /// Reads the numbers from the last line of a saved log.
        void readNumbers(const QString &dir);
        void updateLastRun();
        HTTraQt* mainWindow;
        QLabel *lastRun;
        MirrorInfo shown;
        std::optional<MirrorEnd> endState; ///< unset until a mirror ends
        QString endMessage; ///< the engine's message for a failed mirror
        QString endReason; ///< the engine's reason name for a failed or rolled-back mirror
        int failedLinks = 0; ///< how many links failed during the mirror shown
};

#endif
