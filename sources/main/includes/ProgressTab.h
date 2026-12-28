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

#ifndef PROCESSTABULATOR_H
#define PROCESSTABULATOR_H

#include <QLabel>
#include <QPushButton>
#include <QTableWidget>
#include <QWidget>
#include <QString>
#include <QStandardItemModel>
#include <QVector>

#include "httraqt.h"


class HTTraQt;
class QEvent;
class QObject;
class QResizeEvent;
class QStackedWidget;
class QTabWidget;
class QComboBox;
class QLineEdit;
class LogView;
class MirrorHead;

class ProgressTab: public QWidget, public cTranslator
{
        Q_OBJECT
    public:
        ProgressTab(QWidget *parent = 0, Qt::WindowFlags fl = Qt::WindowType::Widget);
        void translateTab();
        void inProcessRefresh();
        /// Shows the log lines and failed links the engine queued since the last call.
        void showLog();
        void clearLog();
        /// Moves the Log and Failed links pages from @p from to @p to, and hides @p to while it is empty.
        void moveLogPages(QTabWidget *from, QTabWidget *to);
        /// Shows the saved log of a mirror that ran before, in place of the live one.
        void loadLog(const QString &dir);
        /// Shows the state that the mirror is in.
        void showState();

        /// The columns of progressSheet.
        enum Column { Operation, File, Progress, Size, Skip, ColumnCount };

        MirrorHead *head;
        QTabWidget *tabWidget;
        QWidget *tabWidgetPage1; ///< the current transfers
        QWidget *tabLog;
        QWidget *tabFailed;
        QTableWidget *progressSheet;
        QTableWidget *failedSheet;
        LogView *logView;
        QPushButton *logFileButton;
        QPushButton *pauseButton;
        QPushButton *stopPageButton;
        QPushButton *modifyButton;
        QLabel *inforun; ///< what the mirror does now
        QLabel *i0;      ///< bytes saved
        QLabel *i1;      ///< time
        QLabel *i2;      ///< links scanned
        QLabel *i3;      ///< connections
        QLabel *i4;      ///< transfer rate
        QLabel *i5;      ///< errors
        QLabel *i6;      ///< files written
        QLabel *i7;      ///< files updated

    public slots:
        /// Opens the details window of the transfer on row @p row, unless the row is empty or @p column is the cancel button.
        void showTransfer(int row, int column);
        /// Refreshes the page from the engine's state. It hides QWidget::update().
        void update();

    private slots:
        void cancelDwnload();

    protected:
        /// Scrolls the log back to the start of its lines each time it is shown.
        bool eventFilter(QObject *watched, QEvent *event) override;
        void resizeEvent(QResizeEvent *event) override;

    private:
        QWidget *buildTransfers();
        QWidget *buildLog();
        QWidget *buildFailed();
        /// Shows @p text as the file of row @p row.
        void setRowName(int row, const QString &text, const QString &tip = QString());
        /// Shows the log, or says that it is empty.
        void updateEmptyLog();
        void updateFailedCount();
        void addFailed(const QString &url, const QString &reason);
        QStackedWidget *logStack;
        QStackedWidget *failedStack;
        QComboBox *logFilter;
        QLineEdit *logFind;
        QLabel *l_actconn;
        QLabel *l_updated;
        /// Fits the columns to the page width, keeping the Skip column as wide as its button.
        void sizeColumns();
        /// Sets the tray icon tooltip to @p text unless it already shows it.
        void setTrayToolTip(const QString &text);
        /// Sets the status line, and returns the parse's percent done, or 0 when not parsing, paused or stopping.
        int updateStatusLine();
        /// Shows the counters, with @p lnk as the link count.
        void updateCounters(const QString &lnk);
        /// Shows the transfer rows, and the parse's @p parsePercent on row 0 when it is not 0.
        void updateTransferRows(int parsePercent);
        /// Shows the progress in the title, or in the tray tooltip when @p isIconic.
        void updateTitle(const QString &lnk, bool isIconic);

        HTTraQt* mainWindow;
        QVector<QPushButton*> cancelButtons;
        bool scanningShown = false; // row 0 showed the parse at the last refresh

};

#endif
