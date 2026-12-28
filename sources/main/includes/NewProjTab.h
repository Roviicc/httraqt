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

#ifndef NEWPROJECTWIDGET_H
#define NEWPROJECTWIDGET_H

#include <QComboBox>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QWidget>
#include "httraqt.h"


class HTTraQt;
class QGridLayout;
class ElidedLabel;
class QTimer;
struct ProjectRef;

class NewProjTab : public QWidget, public cTranslator
{
        Q_OBJECT

    public:
        NewProjTab(QWidget* parent = 0, Qt::WindowFlags fl = Qt::WindowType::Widget);
        ~NewProjTab();
        void translateTab();
        bool testIt();
        void rebuildDirList();
        void selectProj(const QString &name);
        /// Lists project @p name in the current base folder, even with no settings yet, and selects it.
        void showProject(const QString &name);
        /// Makes @p project the current one and shows it in the fields, without changing the page.
        void showProject(const ProjectRef &project);
        /// Empties the name and category, as in a window just opened.
        void clearEntry();
        /// Enables Next only while the name box holds a usable project name.
        void updateNext();
        /// Does the name box name a project that has saved settings?
        bool namesSavedProject() const;
        /// Does the name box hold a usable project name?
        bool hasName() const;
        /// Puts @p field right of the base path.
        void setActionField(QWidget *field);
        /// Shows @p text as the reason why the base path cannot be used, or no error for "".
        void showPathError(const QString &text);

        QLabel *label01; ///< names the project name box
        QLabel *label02; ///< names the category box
        QLabel *label03; ///< says what the typed name stands for
        QLabel *label04; ///< names the base path box
        ElidedLabel *savedIn; ///< says where the project goes, or why it cannot
        QComboBox *comboProjName;
        QComboBox *comboProjCat;
        QLineEdit *editBasePath;
        QPushButton *label1228; ///< chooses the base path

    signals:
        /// The user is changing the name or the folder, so the project shown before is no longer the one meant.
        void projectEdited();
        /// The user named or picked a project that has saved settings.
        void savedProjectNamed();

    protected:
        QStringList currentsubdirs;

    protected:
        void dragEnterEvent(QDragEnterEvent *event) override;
        void dropEvent(QDropEvent *event) override;

    private:
        QString editedName;
        HTTraQt* mainWindow;
        bool categoryEdited = false; // Did the user change the category since Next last ran?
        /// Shows the saved URL and category of the project Next would open for @p typed, or the "new project" label.
        void showProjectInfo(const QString &typed);
        /// Shows the folder that the project will use.
        void updateSavedIn();
        QGridLayout *grid;
        QTimer *settle; ///< waits for a pause in the typing

    private slots:
        void workDirChanged();
        void projectInfoSelected();
        void projectInfoEntered();
        void projectNameEdited(const QString &typed);

        void onBrowseProject();
};

#endif

