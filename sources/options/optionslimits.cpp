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

#include <cfloat>
#include <climits>
#include <QRegularExpressionValidator>

#include "includes/OptionsDialog.h"
#include "includes/optionslimits.h"
#include "../main/includes/httraqt.h"
#include "../main/includes/engineinfo.h"
#include "includes/limitfield.h"

optionsLimits::optionsLimits(QWidget* parent, Qt::WindowFlags fl)
    : OptionsPage(parent, fl), Ui::limitsForm()
{
    setupUi(this);

    QStringList maxTime;
    maxTime << "" << "180" << "360" << "720" << "1800" << "3600" << "7200"; // WinHTTrack's presets, here and below
    limitsForm::comboMaxTime->insertItems(0, maxTime);    // max time overall
    limitsForm::comboMaxTime->setDuplicatesEnabled(false);

    QStringList connSec;
    connSec << "" << "0.017" << "0.1" << "1" << "2" << "5" << "10";
    limitsForm::comboMaxConn->insertItems(0, connSec);    // max connections/sec
    limitsForm::comboMaxConn->setDuplicatesEnabled(false);

    limitsForm::comboMaxDep->insertItems(0, {"", "0", "1", "2", "3", "4", "5", "10", "20"}); // max depth
    limitsForm::comboMaxDep->setDuplicatesEnabled(false);

    QStringList extD;
    extD << "" << "0" << "1" << "2" << "3";
    limitsForm::comboMaxExtDep->insertItems(0, extD); // max links
    limitsForm::comboMaxExtDep->setDuplicatesEnabled(false);

    QStringList maxLinks;
    maxLinks << "" << "100000" << "200000" << "500000" << "1000000" << "5000000" << "10000000"; // "" leaves it unset
    limitsForm::comboMaxLinks->insertItems(0, maxLinks);    // max links
    limitsForm::comboMaxLinks->setDuplicatesEnabled(true);

    QStringList maxTransferRate;
    maxTransferRate << "" << "0.0001" << "0.001" << "0.01" << "0.1" << "0.5" << "1" << "5" << "20" << "50" << "75" << "100" << "250";
    limitsForm::comboMaxTransf->insertItems(0, maxTransferRate);   // max transfer rate
    limitsForm::comboMaxTransf->setDuplicatesEnabled(false);

    checkWhenTyped({
        {limitsForm::comboMaxTime, 0, 99999, NumberKind::Whole},
        {limitsForm::comboMaxConn, 0, FLT_MAX, NumberKind::Decimal}, // the engine keeps maxconn in a float
        {limitsForm::comboMaxDep, 0, 9999, NumberKind::Whole},
        {limitsForm::comboMaxExtDep, 0, 9999, NumberKind::Whole},
        {limitsForm::comboMaxLinks, 0, INT_MAX, NumberKind::Whole},
        {limitsForm::comboMaxTransf, 0, 1000, NumberKind::Decimal}, // MB/s
    });

    setLimitsCues(*this, *engineDefaults());
    limitsForm::comboMaxTime->setToolTip(this->dialog->translate(_MAX_TIME_TIP));
    limitsForm::editMaxHtml->setToolTip(this->dialog->translate(_MAX_SIZE_HTML_TIP));
    limitsForm::editMaxNHtml->setToolTip(this->dialog->translate(_MAX_SIZE_NHTML_TIP));
    limitsForm::editMaxSize->setToolTip(this->dialog->translate(_SIZE_LIMIT_TIP));
    limitsForm::editPause->setToolTip(this->dialog->translate(_PAUSE_DOWN_TIP));
    limitsForm::comboMaxConn->setToolTip(this->dialog->translate(_MAX_CONN_SEC_TIP));
    limitsForm::comboMaxLinks->setToolTip(this->dialog->translate(_MAX_LINKS_TIP));

    initTextPoints();

    limitsForm::labelMaxHtml->setText("MB");
    limitsForm::labelMaxNHtml->setText("MB");
    limitsForm::labelMaxSize->setText("MB");
    limitsForm::labelMaxTransf->setText("MB/s");

    for (QLineEdit *edit : {limitsForm::editMaxHtml, limitsForm::editMaxNHtml, limitsForm::editMaxSize, limitsForm::comboMaxTransf->lineEdit(), limitsForm::comboMaxConn->lineEdit()}) {
        setLimitValidator(*edit);
    }
    limitsForm::editPause->setValidator(new QRegularExpressionValidator(QRegularExpression("[0-9]*"), limitsForm::editPause));
    arrange();
}


void optionsLimits::arrange()
{
    using F = Ui::limitsForm;
    startRows();
    newCard();
    addRow(F::label1141, F::comboMaxDep);
    addRow(F::label1143, F::comboMaxExtDep);
    newCard();
    addRow(F::label1205, F::editMaxHtml, 160, F::labelMaxHtml);
    addRow(F::label1209_2, F::editMaxNHtml, 160, F::labelMaxNHtml);
    addRow(F::label1206, F::editMaxSize, 160, F::labelMaxSize);
    addRow(F::label1210, F::editPause, 160, F::label65535_3_2);
    newCard();
    addRow(F::label1207, F::comboMaxTime, 160, F::label65535_3);
    addRow(F::label1208, F::comboMaxTransf, 180, F::labelMaxTransf);
    addRow(F::label1211, F::comboMaxConn);
    addRow(F::label1212, F::comboMaxLinks);

    for (QLineEdit *edit : {F::editMaxHtml, F::editMaxNHtml, F::editMaxSize, F::comboMaxTime->lineEdit()}) {
        edit->setPlaceholderText(this->dialog->translate(_UI_NO_LIMIT));
    }

    F::editPause->setPlaceholderText(this->dialog->translate(_UI_NO_PAUSE));
}


QLineEdit *optionsLimits::unreadableField() const
{
    for (QLineEdit *edit : {limitsForm::editMaxHtml, limitsForm::editMaxNHtml, limitsForm::editMaxSize, limitsForm::comboMaxTransf->lineEdit(), limitsForm::comboMaxConn->lineEdit()}) {
        if (!edit->text().isEmpty() && readLimit(edit->text()) == -1.0) {
            return edit;
        }
    }

    bool ok;
    limitsForm::editPause->text().toLongLong(&ok); // the pause is saved as 64 bits

    return limitsForm::editPause->text().isEmpty() || ok ? nullptr : limitsForm::editPause;
}


void optionsLimits::initTextPoints()
{
    *opts << trWidgets {
        limitsForm::label1141, _MAX_DEPTH, "", LABEL, 0
    };
    *opts << trWidgets {
        limitsForm::label1143, _MAX_EXT_DEPTH, "", LABEL, 0
    };
    *opts << trWidgets {
        limitsForm::label1205, _MAX_SIZE_HTML, "", LABEL, 0
    };
    *opts << trWidgets {
        limitsForm::label1209_2, _MAX_SIZE_NHTML, "", LABEL, 0
    };
    *opts << trWidgets {
        limitsForm::label1206, _SITE_SIZE_LIMIT, "", LABEL, 0
    };
    *opts << trWidgets {
        limitsForm::label1210, _PAUSE_DOWN, "", LABEL, 0
    };
    *opts << trWidgets {
        limitsForm::label1207, _MAX_TIME, "", LABEL, 0
    };
    *opts << trWidgets {
        limitsForm::label1208, _MAX_RATE, "", LABEL, 0
    };
    *opts << trWidgets {
        limitsForm::label1211, _MAX_CONN_SEC, "", LABEL, 0
    };
    *opts << trWidgets {
        limitsForm::label1212, _MAX_LINKS, "", LABEL, 0
    };
    *opts << trWidgets {
        limitsForm::comboMaxDep, -1, "Depth", COMBOBOX, 0
    };
    *opts << trWidgets {
        limitsForm::comboMaxExtDep, -1, "ExtDepth", COMBOBOX, 0
    };
    *opts << trWidgets {
        limitsForm::comboMaxTime, -1, "MaxTime", COMBOBOX, 0
    };
    *opts << trWidgets {
        limitsForm::comboMaxTransf, -1, "MaxRate", COMBOBOX, 0.0
    };
    *opts << trWidgets {
        limitsForm::comboMaxConn, -1, "MaxConn", COMBOBOX, 0
    };
    *opts << trWidgets {
        limitsForm::comboMaxLinks, -1, "MaxLinks", COMBOBOX, 0
    };
    *opts << trWidgets {
        limitsForm::editMaxHtml, -1, "MaxHtml", EDITLINE, 0.0
    };
    *opts << trWidgets {
        limitsForm::editMaxNHtml, -1, "MaxOther", EDITLINE, 0.0
    };
    *opts << trWidgets {
        limitsForm::editMaxSize, -1, "MaxAll", EDITLINE, 0.0
    };
    *opts << trWidgets {
        limitsForm::editPause, -1, "MaxWait", EDITLINE, 0
    };
}
