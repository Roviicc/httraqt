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
#include "includes/NewProjTab.h"
#include "includes/OptionsTab.h"
#include "includes/buttonPanel.h"
#include "includes/resourcedirs.h"
#include "includes/uikit.h"

#include <QHBoxLayout>
#include <QShortcut>

buttonPanel::buttonPanel(QWidget *parent, Qt::WindowFlags fl)
    : QWidget(parent, fl)
{
    this->mainWindow = static_cast<HTTraQt*>(parent);
    setObjectName("buttonsForm");

    saveButton = makeButton(this, ButtonKind::Ghost);
    stopButton = makeButton(this);
    nextButton = makeButton(this, ButtonKind::Primary);
    saveButton->setObjectName("saveButton");
    stopButton->setObjectName("stopButton");
    nextButton->setObjectName("nextButton");
    QHBoxLayout *row = new QHBoxLayout(this);
    row->setContentsMargins(24, 16, 24, 20);
    row->setSpacing(8);

    for (QPushButton *b : {saveButton, stopButton, nextButton}) {
        setButtonLarge(b);
        row->addWidget(b);

        if (b == saveButton) {
            row->addStretch(1);
        }
    }

    connect(nextButton, &QPushButton::clicked, this, &buttonPanel::onNext);
    connect(stopButton, &QPushButton::clicked, this, &buttonPanel::onStop);
    connect(saveButton, &QPushButton::clicked, this, &buttonPanel::onSave);

    // As in WinHTTrack, Escape presses Cancel on the progress page.
    escape = new QShortcut(QKeySequence(Qt::Key_Escape), mainWindow);
    connect(escape, &QShortcut::activated, stopButton, &QAbstractButton::click);

    onButtons(0);
}

void buttonPanel::onStop()
{
    // progress tab
    if (mainWindow->currentTab == 4) {
        if (MessageBox::ask(mainWindow, translate(_STOPQ), translate(_STOPQ) + "\n" + translate(_UI_STOP_HELP), translate(_UI_STOP), translate(_UI_KEEP_RUNNING))) {
            mainWindow->onStopAll();
        }
    } else if (mainWindow->currentTab >= 1 && mainWindow->currentTab <= 3) {
        mainWindow->restartWizard(); // Cancel, as in WinHTTrack
    } else {
        mainWindow->onQuit();
    }
}


void buttonPanel::translateButtons()
{
    saveButton->setText(translate(_UI_SAVE_ONLY));
    saveButton->setToolTip(translate(_SAV_SETTINGS));
    stopButton->setText(translate(_CANCEL));

    const ConfirmTab *confirm = mainWindow->confirmTab();
    const QString at = confirm != nullptr ? confirm->startTime() : QString();
    nextButton->setText(at.isEmpty() ? translate(_UI_START_MIRROR) : translate(_UI_START_AT).arg(at));
}


void buttonPanel::onButtons(int n)
{
    if (n < 0 || n > 5) {
        return;
    }

    translateButtons();
    escape->setEnabled(n == 4 && !mainWindow->showsList());
    stopButton->setEnabled(n >= 1);
    updateFooter();
}


void buttonPanel::updateFooter()
{
    const int page = mainWindow->currentTab;
    const bool form = page >= 1 && page <= 3;

    if (!form) {
        saveButton->setEnabled(false);
        nextButton->setEnabled(false);
        return;
    }

    translateButtons();
    const bool named = mainWindow->newProjTab()->hasName();
    saveButton->setEnabled(named);
    nextButton->setEnabled(named && mainWindow->optionsTab()->hasAddresses());
}


void buttonPanel::onHelp()
{
    mainWindow->openHelp(guideUrl(mainWindow->helpDirs, wizardHelpTopic(mainWindow->currentTab)));
}


void buttonPanel::onSave()
{
    std::ignore = mainWindow->saveForm();
}


void buttonPanel::onNext()
{
    std::ignore = mainWindow->startForm();
}
