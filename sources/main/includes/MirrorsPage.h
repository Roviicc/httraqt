// SPDX-License-Identifier: GPL-3.0-or-later

// The start page: every project in the base folder, with its state.

#ifndef MIRRORSPAGE_H
#define MIRRORSPAGE_H

#include <optional>
#include <QAbstractTableModel>
#include <QWidget>
#include "mirrorlist.h"

class ElidedLabel;
class EmptyState;
class QLineEdit;
class QMenu;
class QPushButton;
class QStackedWidget;
class QTableView;

/// Which projects the list shows.
struct MirrorFilter {
    enum Kind { All, Running, Interrupted, Finished, NoSettings, Category };
    Kind kind = All;
    QString category; ///< for Category; "" means the projects without one

    bool takes(const MirrorInfo &mirror) const;
    bool operator==(const MirrorFilter &other) const { return kind == other.kind && category == other.category; }
};

class MirrorModel : public QAbstractTableModel
{
        Q_OBJECT

    public:
        enum Column { Name, Url, Status, Category, LastRun, More, ColumnCount };
        using QAbstractTableModel::QAbstractTableModel;
        void setMirrors(const QList<MirrorInfo> &list);
        const MirrorInfo &at(int row) const { return shown.at(row); }
        int rowCount(const QModelIndex &parent = QModelIndex()) const override;
        int columnCount(const QModelIndex &parent = QModelIndex()) const override;
        QVariant data(const QModelIndex &index, int role) const override;
        QVariant headerData(int section, Qt::Orientation orientation, int role) const override;

    private:
        QList<MirrorInfo> shown;
};

class MirrorsPage : public QWidget
{
        Q_OBJECT

    public:
        enum Action { Show, Continue, Update, Browse, OpenFolder, ModifyOptions, ViewLog, Delete, ChangeLimits };

        explicit MirrorsPage(QWidget *parent);
        void translateTab();
        /// Reads the projects of @p baseDir again. @p running, when set, replaces the entry of its folder.
        void reload(const QString &baseDir, const std::optional<MirrorInfo> &running);
        void setFilter(const MirrorFilter &filter);
        const MirrorFilter &filter() const { return shownFilter; }
        /// Shows the search field and puts the cursor in it.
        void startSearch();
        const QList<MirrorInfo> &mirrors() const { return all; }
        bool baseMissing() const { return missing; }
        /// Shows where a dragged address would go, or the list again for an empty @p address.
        void showDrop(const QString &address);
        /// Returns the menu for @p mirror. The caller deletes it.
        QMenu *rowMenu(const MirrorInfo &mirror);

        QTableView *table;
        QPushButton *newButton;
        QPushButton *filterButton;
        QLineEdit *searchEdit;

    signals:
        void newRequested();
        void openRequested();
        void pathRequested();
        void retryRequested();
        void actionRequested(int action, const QString &dir);
        void filterChanged();

    protected:
        void resizeEvent(QResizeEvent *event) override;
        void showEvent(QShowEvent *event) override;
        bool eventFilter(QObject *watched, QEvent *event) override;

    private:
        void refill();
        void sizeColumns();
        void popupFor(int row, const QPoint &globalPos);
        QString filterTitle() const;
        QList<MirrorInfo> all;
        MirrorFilter shownFilter;
        QString base;
        bool missing = false;
        MirrorModel *model;
        ElidedLabel *titleLabel;
        QStackedWidget *stack;
        EmptyState *first;
        EmptyState *noMatch;
        EmptyState *noBase;
        QWidget *drop;
        QPushButton *firstNew;
        QPushButton *firstOpen;
        QPushButton *clearButton;
        QPushButton *pathButton;
        QPushButton *retryButton;
};

/// Returns the icon, the word and the colour of @p state.
void mirrorStateLook(MirrorInfo::State state, QString *icon, QString *text, int *tone);

#endif
