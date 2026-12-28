// SPDX-License-Identifier: GPL-3.0-or-later

#include "includes/LogView.h"

#include <QPainter>
#include <QRegularExpression>
#include <QSyntaxHighlighter>
#include <QTextBlock>

#include "includes/LogDialog.h"
#include "includes/icons.h"
#include "includes/theme.h"

using Theme::color;


LogLine parseLogLine(const QString &line)
{
    static const QRegularExpression parts("^(?:(\\d\\d:\\d\\d:\\d\\d)\\t)?(Panic|Error|Warning|Info|Debug|Trace):[ \\t]*");
    const QRegularExpressionMatch m = parts.match(line);
    LogLine found;

    if (!m.hasMatch()) {
        return found;
    }

    const QString type = m.captured(2);
    found.kind = type == "Error" || type == "Panic" ? LogLine::Error : type == "Warning" ? LogLine::Warning
                 : type == "Info" ? LogLine::Info : LogLine::Debug;
    found.timeLength = int(m.capturedLength(1));
    found.textStart = int(m.capturedLength());
    return found;
}


namespace
{
class LogColors : public QSyntaxHighlighter
{
    public:
        explicit LogColors(QTextDocument *doc) : QSyntaxHighlighter(doc) {}

    protected:
        void highlightBlock(const QString &text) override
        {
            const LogLine line = parseLogLine(text);

            if (line.kind == LogLine::Error || line.kind == LogLine::Warning) {
                setFormat(0, int(text.size()), color(line.kind == LogLine::Error ? Theme::Danger : Theme::Warning));
            } else if (line.kind == LogLine::Debug) {
                setFormat(0, int(text.size()), color(Theme::TextSecondary));
            }

            setFormat(0, line.timeLength, color(Theme::TextSecondary));
        }
};
}


LogView::LogView(QWidget *parent) : QPlainTextEdit(parent)
{
    setReadOnly(true);
    setLineWrapMode(QPlainTextEdit::NoWrap);
    setFrameShape(QFrame::NoFrame);
    Theme::setType(this, Theme::Mono);
    setTabStopDistance(12);
    setViewportMargins(40, 4, 0, 4);
    gutter = new QWidget(this);
    gutter->installEventFilter(this);
    connect(this, &QPlainTextEdit::updateRequest, gutter, qOverload<>(&QWidget::update));
    new LogColors(document());
    connect(document(), &QTextDocument::contentsChange, this, [this](int from, int, int) {
        if (hideBits != 0) {
            hideBlocks(document()->findBlock(from).blockNumber());
        }
    });
}


void LogView::hideBlocks(int first)
{
    for (QTextBlock b = document()->findBlockByNumber(qMax(0, first)); b.isValid(); b = b.next()) {
        const LogLine::Kind kind = parseLogLine(b.text()).kind;
        b.setVisible(!(kind == LogLine::Debug && (hideBits & HideDebug)) && !(kind == LogLine::Info && (hideBits & HideInfo)));
    }
}


void LogView::setHidden(int hide)
{
    hideBits = hide;
    hideBlocks(0);
    document()->markContentsDirty(0, document()->characterCount());
    viewport()->update();
}


bool LogView::findNext(const QString &what)
{
    if (what.isEmpty()) {
        return false;
    }

    const QTextCursor before = textCursor();

    if (find(what)) {
        return true;
    }

    // At the end, search again from the top.
    moveCursor(QTextCursor::Start);

    if (find(what)) {
        return true;
    }

    setTextCursor(before);
    return false;
}


void LogView::changeEvent(QEvent *event)
{
    QPlainTextEdit::changeEvent(event);

    if (event->type() == QEvent::PaletteChange) {
        for (QSyntaxHighlighter *h : document()->findChildren<QSyntaxHighlighter *>()) {
            h->rehighlight();
        }
    }
}


// Calls DRAW with the rectangle and the kind of each visible block, in the viewport's coordinates.
template <class F> void LogView::eachBlock(F draw) const
{
    for (QTextBlock b = firstVisibleBlock(); b.isValid(); b = b.next()) {
        const QRectF box = blockBoundingGeometry(b).translated(contentOffset());

        if (box.top() > viewport()->height()) {
            break;
        }

        if (b.isVisible()) {
            draw(box, parseLogLine(b.text()).kind);
        }
    }
}


void LogView::resizeEvent(QResizeEvent *event)
{
    QPlainTextEdit::resizeEvent(event);
    // The frame draws the left border, so stay inside it.
    gutter->setGeometry(frameWidth(), viewport()->y(), viewport()->x() - frameWidth(), viewport()->height());
}


bool LogView::eventFilter(QObject *watched, QEvent *event)
{
    if (watched != gutter || event->type() != QEvent::Paint) {
        return QPlainTextEdit::eventFilter(watched, event);
    }

    QPainter p(gutter);
    const int px = Theme::scaled(14);
    p.fillRect(gutter->rect(), palette().color(QPalette::Base));
    eachBlock([&](const QRectF & box, LogLine::Kind kind) {
        if (kind == LogLine::Error || kind == LogLine::Warning) {
            p.fillRect(QRectF(0, box.top(), gutter->width(), box.height()), color(kind == LogLine::Error ? Theme::DangerWash : Theme::WarningWash));
        }

        if (kind != LogLine::Other) {
            Icons::paint(&p, kind == LogLine::Error ? "failed" : kind == LogLine::Warning ? "warning" : "info",
                         QRect(16, qRound(box.center().y()) - px / 2, px, px),
                         color(kind == LogLine::Error ? Theme::Danger : kind == LogLine::Warning ? Theme::Warning : Theme::TextSecondary));
        }
    });
    return true;
}


void LogView::paintEvent(QPaintEvent *event)
{
    QPainter p(viewport());
    eachBlock([&](const QRectF & box, LogLine::Kind kind) {
        if (kind == LogLine::Error || kind == LogLine::Warning) {
            p.fillRect(QRectF(0, box.top(), viewport()->width(), box.height()), color(kind == LogLine::Error ? Theme::DangerWash : Theme::WarningWash));
        }
    });
    p.end();
    QPlainTextEdit::paintEvent(event);
}
