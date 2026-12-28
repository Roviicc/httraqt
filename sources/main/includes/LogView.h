// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef LOGVIEW_H
#define LOGVIEW_H

#include <QPlainTextEdit>
#include <QString>

/// The parts of one line of the engine's log, live ("Error: text") or saved ("HH:MM:SS<tab>Error: <tab>text").
struct LogLine {
    enum Kind { Other, Info, Debug, Warning, Error };
    Kind kind = Other;
    int timeLength = 0; ///< how many characters the time takes at the start
    int textStart = 0;  ///< where the message starts
};

LogLine parseLogLine(const QString &line);

/// Shows log lines, with an icon beside each and a tint behind the warnings and errors.
class LogView : public QPlainTextEdit
{
        Q_OBJECT

    public:
        explicit LogView(QWidget *parent);
        /// Hides the Debug and Info lines, by the bits of LogHide.
        void setHidden(int hide);
        /// Selects the next place that holds @p what, from the top again after the last. Returns false when there is none.
        bool findNext(const QString &what);

    protected:
        void paintEvent(QPaintEvent *event) override;
        void resizeEvent(QResizeEvent *event) override;
        void changeEvent(QEvent *event) override;
        bool eventFilter(QObject *watched, QEvent *event) override;

    private:
        template <class F> void eachBlock(F draw) const;
        void hideBlocks(int first);
        QWidget *gutter; ///< holds the icons, left of the text
        int hideBits = 0;
};

#endif
