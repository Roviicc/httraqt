// SPDX-License-Identifier: GPL-3.0-or-later

// The look that the options and the preferences share: a list of pages on the left, the page on a sheet.

#ifndef SETTINGSFRAME_H
#define SETTINGSFRAME_H

#include <QList>

#include "uikit.h"

class QHBoxLayout;
class QLabel;
class QLineEdit;
class QPushButton;
class QScrollArea;
class QVBoxLayout;
class SidebarItem;

class SettingsFrame : public Card
{
        Q_OBJECT

    public:
        explicit SettingsFrame(QWidget *parent);
        /// Adds a heading above the pages that follow.
        void addGroup(const QString &name);
        /// Adds a page to the list. Its number is its place in the order of the calls.
        SidebarItem *addPage(const QString &icon, const QString &name);
        SidebarItem *page(int n) const { return items[n]; }
        /// Marks the page @p n in the list, or none for -1.
        void setCurrent(int n);
        /// Shows @p first, then @p second in bold, at the top of the sheet.
        void setPath(const QString &first, const QString &second);
        /// Makes room for buttons below the page and returns it.
        QHBoxLayout *addFooter();

        QPushButton *backButton;
        QLineEdit *searchEdit; ///< hidden at first
        QScrollArea *scroll;
        QVBoxLayout *column;   ///< the pages go here

    signals:
        void pageRequested(int n);

    private:
        QVBoxLayout *list;
        QVBoxLayout *sheet;
        ElidedLabel *pathFirst;
        QWidget *pathMark;
        QLabel *pathSecond;
        QList<SidebarItem *> items;
};

#endif
