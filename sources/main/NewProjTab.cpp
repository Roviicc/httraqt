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

#include <QFileDialog>
#include <QComboBox>
#include <QDir>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QFileInfo>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QString>
#include <QStringList>
#include <QTimer>
#include <QVBoxLayout>
#include <QWidget>
#include <QMimeData>


#include "includes/NewProjTab.h"
#include "includes/projectfiles.h"
#include "includes/usersettings.h"
#include "includes/buttonPanel.h"
#include "includes/uikit.h"


// A field with its name above it.
static QVBoxLayout *fieldColumn(QLabel *name, QWidget *field)
{
    QVBoxLayout *column = new QVBoxLayout;
    column->setSpacing(6);
    column->addWidget(name);
    column->addWidget(field);
    return column;
}


NewProjTab::NewProjTab(QWidget* parent, Qt::WindowFlags fl)
    : QWidget(parent, fl)
{
    this->mainWindow = static_cast<HTTraQt*>(parent);
    setObjectName("NewProjTab");

    label01 = makeLabel(this, Theme::BodyStrong);
    label02 = makeLabel(this, Theme::BodyStrong);
    label03 = makeLabel(this, Theme::Small, Theme::TextSecondary, true);
    // The hint keeps its line while hidden, so the fields do not move as the user types.
    QSizePolicy hint = label03->sizePolicy();
    hint.setRetainSizeWhenHidden(true);
    label03->setSizePolicy(hint);
    label04 = makeLabel(this, Theme::BodyStrong);
    savedIn = new ElidedLabel(this, Theme::Small, Theme::TextSecondary);
    comboProjName = new QComboBox(this);
    comboProjCat = new QComboBox(this);
    editBasePath = new QLineEdit(this);
    label1228 = makeButton(this, ButtonKind::IconOnly, "folder-open");

    const QList<QPair<QWidget *, const char *> > names = {{label01, "label01"}, {label02, "label02"}, {label03, "label03"}, {label04, "label04"},
        {comboProjName, "comboProjName"}, {comboProjCat, "comboProjCat"}, {editBasePath, "editBasePath"}, {label1228, "label1228"}, {savedIn, "savedIn"}
    };

    for (const QPair<QWidget *, const char *> &n : names) {
        n.first->setObjectName(n.second);
    }

    for (QComboBox *box : {comboProjName, comboProjCat}) {
        box->setEditable(true);
        box->setInsertPolicy(QComboBox::NoInsert);
        box->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        box->setMinimumContentsLength(8);
        box->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    }

    label01->setBuddy(comboProjName);
    label02->setBuddy(comboProjCat);
    label04->setBuddy(editBasePath);

    QWidget *path = new QWidget(this);
    QHBoxLayout *pathRow = new QHBoxLayout(path);
    pathRow->setContentsMargins(0, 0, 0, 0);
    pathRow->setSpacing(6);
    pathRow->addWidget(editBasePath, 1);
    pathRow->addWidget(label1228);

    grid = new QGridLayout(this);
    grid->setContentsMargins(0, 0, 0, 0);
    grid->setHorizontalSpacing(16);
    grid->setVerticalSpacing(0);
    grid->setColumnStretch(0, 1);
    grid->setColumnStretch(1, 1);
    QVBoxLayout *nameColumn = fieldColumn(label01, comboProjName);
    nameColumn->addWidget(label03);
    nameColumn->addStretch(1);
    QVBoxLayout *categoryColumn = fieldColumn(label02, comboProjCat);
    categoryColumn->addStretch(1);
    QVBoxLayout *pathColumn = fieldColumn(label04, path);
    pathColumn->addWidget(savedIn);
    pathColumn->addStretch(1);
    grid->addLayout(nameColumn, 0, 0);
    grid->addLayout(categoryColumn, 0, 1);
    grid->setRowMinimumHeight(1, 10);
    grid->addLayout(pathColumn, 2, 0);

    settle = new QTimer(this);
    settle->setSingleShot(true);
    settle->setInterval(400);
    connect(settle, &QTimer::timeout, this, [this] {
        if (namesSavedProject()) {
            emit savedProjectNamed();
        }
    });

    connect(editBasePath, &QLineEdit::textEdited, this, &NewProjTab::projectEdited);
    connect(editBasePath, &QLineEdit::textChanged, this, &NewProjTab::workDirChanged);
    connect(editBasePath, &QLineEdit::textEdited, settle, qOverload<>(&QTimer::start));
    connect(comboProjName->lineEdit(), &QLineEdit::returnPressed, this, &NewProjTab::projectInfoEntered);
    // The name shown before belongs to another project, so tell the window first.
    connect(comboProjName, &QComboBox::activated, this, &NewProjTab::projectEdited);
    connect(comboProjName, &QComboBox::activated, this, &NewProjTab::projectInfoSelected);
    connect(comboProjName, &QComboBox::activated, settle, [this] { settle->start(0); });
    connect(comboProjName->lineEdit(), &QLineEdit::textEdited, this, &NewProjTab::projectEdited);
    connect(comboProjName->lineEdit(), &QLineEdit::textEdited, this, &NewProjTab::projectNameEdited);
    connect(comboProjName->lineEdit(), &QLineEdit::textEdited, settle, qOverload<>(&QTimer::start));
    connect(comboProjName, &QComboBox::editTextChanged, this, &NewProjTab::updateNext);
    connect(comboProjCat->lineEdit(), &QLineEdit::textEdited, this, [this] { categoryEdited = true; });
    connect(comboProjCat, &QComboBox::activated, this, [this] { categoryEdited = true; });
    connect(label1228, &QPushButton::clicked, this, &NewProjTab::onBrowseProject);
    setAcceptDrops(true);
}


void NewProjTab::setActionField(QWidget *field)
{
    grid->addWidget(field, 2, 1, Qt::AlignTop);
}


void NewProjTab::translateTab(void)
{
    label01->setText(QString(translate(_PROJNAME)).remove(':'));
    label02->setText(QString(translate(_PROJCAT)).remove(':'));
    label04->setText(QString(translate(_BASEPATH)).remove(':'));
    comboProjName->setToolTip(translate(_PROJNAME_TIP));
    comboProjName->lineEdit()->setPlaceholderText(translate(_PROJNAME_TIP));
    comboProjCat->setToolTip(translate(_PROJCAT_TIP));
    comboProjCat->lineEdit()->setPlaceholderText(translate(_UI_NO_CATEGORY));
    editBasePath->setToolTip(translate(_BASEPATH_TIP));
    label1228->setToolTip(translate(_SELECT_PATH_TIP));
    label1228->setAccessibleName(translate(_SELECTPATH));

    if (label1228->icon().isNull()) {
        label1228->setText("...");
    }

    updateSavedIn();
}


bool NewProjTab::hasName() const
{
    return !usableProjectName(editBasePath->text(), comboProjName->currentText()).isEmpty();
}


bool NewProjTab::namesSavedProject() const
{
    const QString base = editBasePath->text();
    const QString name = usableProjectName(base, comboProjName->currentText());

    if (name.isEmpty()) {
        return false;
    }

    const QString profile = projectProfile(base + "/" + name);
    return !profile.isEmpty() && QFileInfo(profile).size() > 0;
}


void NewProjTab::showPathError(const QString &text)
{
    setFieldError(editBasePath, !text.isEmpty());

    if (text.isEmpty()) {
        updateSavedIn();
        return;
    }

    Theme::setTone(savedIn, Theme::Danger);
    savedIn->setText(text);
}


void NewProjTab::updateSavedIn()
{
    setFieldError(editBasePath, false);
    Theme::setTone(savedIn, Theme::TextSecondary);
    const QString base = editBasePath->text();
    const QString name = usableProjectName(base, comboProjName->currentText());
    savedIn->setText(name.isEmpty() ? translate(_UI_OWN_FOLDER) : translate(_UI_SAVED_IN).arg(QDir::toNativeSeparators(base + "/" + name)));
}


NewProjTab::~NewProjTab()
{
}


bool NewProjTab::testIt()
{
    QString baseDir = editBasePath->text();

    if (baseDir.length() <= 0) {
        MessageBox::exec(this, translate(_NODIR), translate(_TYPENEWPROJ), QMessageBox::Critical);
        return (false);
    }

    QDir verz(baseDir);

    if (verz.exists() == false) {
        if (verz.mkpath(baseDir) == false) {
            showPathError(translate(_CANOTCREATEDIR));
            editBasePath->setFocus();
            return (false);
        }
    }

    mainWindow->currentWorkDir = baseDir;

    const QString projName = usableProjectName(baseDir, comboProjName->currentText());

    if (projName.isEmpty()) {
        MessageBox::exec(this, translate(_NOPROJ), translate(_TYPENEWPROJ), QMessageBox::Critical);

        return (false);
    }

    comboProjName->setEditText(projName);
    QString newPrDir = baseDir + "/" + projName + "/hts-cache/";
    mainWindow->currentProject = projName;

    QDir dr(newPrDir);

    if (dr.exists() == false) {
        if (dr.mkpath(newPrDir) == false) {
            showPathError(translate(_CANOTCREATEDIR));
            editBasePath->setFocus();
            return false;
        }
    }

    const bool isNew = projectProfile(baseDir + "/" + projName).isEmpty();
    mainWindow->getOptions();

    // An untouched box may still show the category of the project shown before.
    if (isNew || categoryEdited) {
        mainWindow->SetProfile("Category", comboProjCat->currentText());
    } else {
        QString category;
        mainWindow->GetProfile("Category", category);
        comboProjCat->setCurrentText(category);
    }

    categoryEdited = false;

    return (true);
}


void NewProjTab::rebuildDirList()
{
    const QString typed = comboProjName->currentText();
    currentsubdirs.clear();
    comboProjName->clear();
    const QString selected = comboProjCat->currentText();
    comboProjCat->clear();

    QFileInfoList finfolist;
    QDir dr(mainWindow->currentWorkDir);
    dr.setNameFilters(QStringList("*"));
    dr.setFilter(QDir::Dirs | QDir::NoSymLinks | QDir::NoDotAndDotDot);
    finfolist = dr.entryInfoList();

    for (int i = 0; i < finfolist.size(); ++i) {
        QString tmpNm =  finfolist.at(i).fileName();

        const QString dir = mainWindow->currentWorkDir + "/" + tmpNm;

        // As in WinHTTrack, a mirror made by the command line has no profile but is listed.
        if (isProjectDir(ProjectRef{mainWindow->currentWorkDir, tmpNm})) {
            currentsubdirs << tmpNm;
            const QString found = HTTraQt::profileValue(dir, "Category");

            if (!found.isEmpty() && comboProjCat->findText(found) < 0) {
                comboProjCat->addItem(found);
            }
        }
    }

    comboProjCat->setCurrentText(selected);

    if (editedName.size() > 0) {
        if (currentsubdirs.indexOf(editedName) == -1) {
            currentsubdirs << editedName;
        }
    }

    if (currentsubdirs.size() > 0) {
        int ind;
        comboProjName->setDuplicatesEnabled(false);
        comboProjName->addItems(currentsubdirs);
        // As in WinHTTrack, a refill keeps the typed name rather than showing the first project.
        ind = comboProjName->findText(typed.isEmpty() ? editedName : typed);

        if (ind >= 0) {
            comboProjName->setCurrentIndex(ind);
            return;
        }
    }

    comboProjName->setEditText(typed);
}


void NewProjTab::onBrowseProject()
{
    QString t = editBasePath->text();

    if (t.length() < 1) {
        t = mainWindow->currentWorkDir;
    }

    QString s = QFileDialog::getExistingDirectory(this, translate(_SELECTPATH), t,
                QFileDialog::ShowDirsOnly | QFileDialog::DontResolveSymlinks/* |  QFileDialog::DontUseNativeDialog*/);


    if (s.length() <= 0) {
        return;
    }

    emit projectEdited();
    QDir dd(s);

    if (dd.exists() == false) {
        return;
    }

    mainWindow->currentWorkDir = s;
    // As in WinHTTrack, only the folder is saved, not the options on screen.
    userSettings().setValue("WorkDir", s);

    editBasePath->setText(s);

    editedName = "";

    rebuildDirList();
    settle->start(0);
}


void NewProjTab::workDirChanged()
{
    QString dr = editBasePath->text();
    QDir d(dr);
    updateSavedIn();

    if (dr.isEmpty() || d.exists() == false) {
        return;
    }

    mainWindow->currentWorkDir = dr;
    rebuildDirList();
    mainWindow->refreshMirrors();
}

void NewProjTab::projectInfoEntered()
{
    QString temp = comboProjName->currentText();

    editedName = temp;
}

void NewProjTab::dragEnterEvent(QDragEnterEvent *event)
{
    if (droppedProject(event->mimeData()->urls())) {
        event->acceptProposedAction();
    }
}

// Unlike openProjectPath(), a drop only fills the fields, as in WinHTTrack.
void NewProjTab::dropEvent(QDropEvent *event)
{
    const std::optional<ProjectRef> project = droppedProject(event->mimeData()->urls());

    if (!project) {
        return;
    }

    showProject(*project);
    event->acceptProposedAction();
}

void NewProjTab::showProject(const QString &name)
{
    editedName = name;
    rebuildDirList();
    selectProj(name);
}

void NewProjTab::showProject(const ProjectRef &project)
{
    mainWindow->currentWorkDir = project.baseDir;
    mainWindow->currentProject = project.name;
    editBasePath->setText(project.baseDir);
    showProject(project.name);
}

void NewProjTab::selectProj(const QString &name)
{
    int pos = comboProjName->findText(name);

    if (pos >= 0) {
        comboProjName->setCurrentIndex(pos);
        emit projectInfoSelected();
    }
}

void NewProjTab::clearEntry()
{
    editedName.clear();
    comboProjName->setEditText(QString());
    comboProjCat->setEditText(QString());
    categoryEdited = false;
}

void NewProjTab::updateNext()
{
    updateSavedIn();

    if (mainWindow->currentTab < 1 || mainWindow->currentTab > 3) {
        return;
    }

    if (!hasName()) {
        label03->hide();
    }

    mainWindow->buttonsWidget->updateFooter();
}

void NewProjTab::projectNameEdited(const QString &typed)
{
    const QString name = cleanProjectName(typed);

    if (name != typed) {
        QLineEdit *edit = comboProjName->lineEdit();
        const int cursor = edit->cursorPosition();
        edit->setText(name);
        edit->setCursorPosition(cursor);
    }

    showProjectInfo(name);

    if (name != typed) {
        label03->setText(translate(_UI_NAME_CLEANED));
        label03->show();
    }
}

void NewProjTab::showProjectInfo(const QString &typed)
{
    const QString name = usableProjectName(mainWindow->currentWorkDir, typed); // the project that Start would use
    const QString dir = mainWindow->currentWorkDir + "/" + name;
    const QString profile = projectProfile(dir);
    const bool saved = !name.isEmpty() && !profile.isEmpty() && QFileInfo(profile).size() > 0;

    if (saved) {
        comboProjCat->setCurrentText(HTTraQt::profileValue(dir, "Category"));
    }

    label03->hide();
}

void NewProjTab::projectInfoSelected()
{
    QString temp = comboProjName->currentText();

    editedName = temp;

    mainWindow->currentProject = temp;
    showProjectInfo(temp);
    rebuildDirList();
}
