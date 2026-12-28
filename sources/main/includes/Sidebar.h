// SPDX-License-Identifier: GPL-3.0-or-later

// The left column of the window: the base folder, the lists of mirrors and the categories.

#ifndef SIDEBAR_H
#define SIDEBAR_H

#include <QAbstractButton>
#include <QScrollArea>
#include "MirrorsPage.h"

class ElidedLabel;
class QLabel;
class QPushButton;
class QVBoxLayout;

/// One line of the sidebar: an icon, a name and a count.
class SidebarItem : public QAbstractButton
{
        Q_OBJECT

    public:
        SidebarItem(QWidget *parent, const QString &icon);
        void setCount(int count);
        int count() const { return number; }
        QSize sizeHint() const override;

    protected:
        /// Shows the whole name of an item that was cut to fit.
        bool event(QEvent *event) override;
        void paintEvent(QPaintEvent *event) override;

    private:
        QString mark;
        int number = -1;
        bool cut = false; ///< the name did not fit at the last paint
};

class Sidebar : public QWidget
{
        Q_OBJECT

    public:
        explicit Sidebar(QWidget *parent);
        void translateTab();
        /// Counts @p mirrors and marks the line of @p filter, unless @p inMirror says that one mirror's page is open.
        void setMirrors(const QString &baseDir, const QList<MirrorInfo> &mirrors, const MirrorFilter &filter);
        /// Puts the keyboard focus on the marked line.
        void focusCurrent();

        SidebarItem *allItem;
        SidebarItem *runningItem;
        SidebarItem *interruptedItem;
        SidebarItem *preferencesItem;
        SidebarItem *helpItem;
        QPushButton *searchButton;

    signals:
        void filterRequested(const MirrorFilter &filter);
        void searchRequested();
        void preferencesRequested();
        void helpRequested();
        void folderRequested();

    protected:
        void paintEvent(QPaintEvent *event) override;
        void keyPressEvent(QKeyEvent *event) override;

    private:
        ElidedLabel *folder;
        QLabel *categoriesLabel;
        QVBoxLayout *categories;
        QList<SidebarItem *> categoryItems;
        QStringList shownCategories;
};

#endif
