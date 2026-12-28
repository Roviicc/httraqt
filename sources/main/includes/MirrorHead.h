// SPDX-License-Identifier: GPL-3.0-or-later

// The top of one mirror's page: the way back, the buttons, the name with its state, and the numbers.

#ifndef MIRRORHEAD_H
#define MIRRORHEAD_H

#include <QWidget>
#include "mirrorlist.h"

class Banner;
class ElidedLabel;
class FlowLayout;
class QHBoxLayout;
class QLabel;
class QPushButton;
class QVBoxLayout;
class StatusLabel;

class MirrorHead : public QWidget
{
        Q_OBJECT

    public:
        enum Stat { Links, Bytes, Written, Rate, Time, Errors, StatCount };

        explicit MirrorHead(QWidget *parent);
        void translate();
        /// Adds @p button at the right of the top bar.
        void addButton(QPushButton *button);
        void setMirror(const QString &name, const QString &url);
        void setState(MirrorInfo::State state);
        void setState(const QString &icon, const QString &text, int tone);
        /// Shows @p text as the value of @p stat, "-" for "", with @p extra in small letters beside it.
        void setStat(Stat stat, const QString &text, const QString &extra = QString());
        QLabel *statName(Stat stat) const { return names[stat]; }
        QLabel *statValue(Stat stat) const { return values[stat]; }

        QPushButton *allButton;
        QLabel *title;
        StatusLabel *status;
        Banner *banner;       ///< above the name, hidden at first
        QHBoxLayout *line;    ///< the line below the numbers

    protected:
        void resizeEvent(QResizeEvent *event) override;

    private:
        /// Gives the numbers narrower columns in a small window, so that they stay on one line.
        void sizeStats();
        ElidedLabel *crumb;
        ElidedLabel *address;
        QHBoxLayout *bar;
        FlowLayout *buttons;
        QLabel *names[StatCount];
        QWidget *cells[StatCount];
        QLabel *values[StatCount];
        QLabel *extras[StatCount];
};

#endif
