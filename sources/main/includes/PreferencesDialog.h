// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef PREFERENCESDIALOG_H
#define PREFERENCESDIALOG_H

#include <QDialog>
#include <QList>

class HTTraQt;
class QComboBox;
class SettingsFrame;

/// Language, theme, the notice at the end of a mirror, and the default options. Each choice works at once.
class PreferencesDialog : public QDialog
{
        Q_OBJECT

    public:
        explicit PreferencesDialog(HTTraQt *window);

        QComboBox *languageBox;
        QComboBox *themeBox;

    private:
        /// Builds every page again, in the language of the app.
        void build();
        void showPage(int n);
        HTTraQt *mainWindow;
        SettingsFrame *frame = nullptr;
        QList<QWidget *> pages;
        int shown = 0;
};

#endif
