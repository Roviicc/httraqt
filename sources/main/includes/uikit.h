// SPDX-License-Identifier: GPL-3.0-or-later

// The building blocks that the pages share: labels, cards, banners, empty states and the dialog overlay.

#ifndef UIKIT_H
#define UIKIT_H

#include <QFrame>
#include <QLayout>
#include <QLabel>
#include <QPointer>
#include <QPushButton>
#include <QScrollArea>
#include <QStyledItemDelegate>
#include "appstyle.h"
#include "theme.h"

class QDialogButtonBox;
class QBoxLayout;
class QGridLayout;
class QScrollArea;
class QVBoxLayout;

/// Returns a label in the text style @p type and the colour @p tone.
QLabel *makeLabel(QWidget *parent, Theme::Type type = Theme::Body, Theme::Color tone = Theme::Text, bool wrap = false);
/// Returns a button of the look @p kind with the icon @p icon, or no icon for "".
QPushButton *makeButton(QWidget *parent, ButtonKind kind = ButtonKind::Outline, const QString &icon = QString());
/// Changes the icon of @p button, in the colour that its look asks for.
void setButtonIcon(QPushButton *button, const QString &icon);

/// Gives the buttons of @p box their looks: the one that goes on is filled, Help is quiet.
void styleButtons(QDialogButtonBox *box);

/// A label that ends in "…" when it lacks the room, and then shows its whole text as a tool tip.
class ElidedLabel : public QLabel
{
        Q_OBJECT

    public:
        explicit ElidedLabel(QWidget *parent, Theme::Type type = Theme::Body, Theme::Color tone = Theme::Text);
        QSize minimumSizeHint() const override;
        QSize sizeHint() const override;

    protected:
        void paintEvent(QPaintEvent *event) override;
        bool event(QEvent *event) override;
};

/// One icon at a fixed size.
class IconLabel : public QWidget
{
        Q_OBJECT

    public:
        IconLabel(QWidget *parent, const QString &icon, Theme::Color tone = Theme::TextSecondary, int side = 16);
        void setIcon(const QString &icon, Theme::Color tone);
        QString icon() const { return name; }
        QSize sizeHint() const override;

    protected:
        void paintEvent(QPaintEvent *event) override;

    private:
        QString name;
        Theme::Color color;
        int px;
};

/// An icon and a word, so that a state never depends on colour alone.
class StatusLabel : public QWidget
{
        Q_OBJECT

    public:
        explicit StatusLabel(QWidget *parent);
        void setStatus(const QString &icon, const QString &text, Theme::Color tone);
        QString text() const { return word->text(); }

    private:
        IconLabel *mark;
        QLabel *word;
};

/// A box with round corners.
class Card : public QFrame
{
        Q_OBJECT

    public:
        Card(QWidget *parent, qreal radius, Theme::Color fill, Theme::Color line);
        void setFill(Theme::Color fill, Theme::Color line);

    protected:
        void paintEvent(QPaintEvent *event) override;

    private:
        qreal round;
        Theme::Color fillColor;
        Theme::Color lineColor;
};

/// Puts its items side by side, and on further lines when the width runs out.
class FlowLayout : public QLayout
{
    public:
        FlowLayout(QWidget *parent, int gap);
        ~FlowLayout() override;
        void addItem(QLayoutItem *item) override;
        int count() const override;
        QLayoutItem *itemAt(int index) const override;
        QLayoutItem *takeAt(int index) override;
        bool hasHeightForWidth() const override;
        int heightForWidth(int width) const override;
        void setGeometry(const QRect &rect) override;
        QSize sizeHint() const override;
        QSize minimumSize() const override;

    private:
        /// Places the items in @p rect, or only measures, and returns the height they need.
        int place(const QRect &rect, bool measure) const;
        QList<QLayoutItem *> items;
        int space;
};

/// Lets the page show through a list or a text that is a part of it, not a field.
void showSurface(QAbstractScrollArea *view);

/// A small label for something attached to the form, with a button that removes it.
class Chip : public Card
{
        Q_OBJECT

    public:
        Chip(QWidget *parent, const QString &icon);
        void setText(const QString &text, const QString &tip, const QString &removeName);

    signals:
        void removeClicked();

    private:
        QLabel *word;
        QPushButton *remove;
};

/// A hairline across a page.
class Hairline : public QWidget
{
        Q_OBJECT

    public:
        explicit Hairline(QWidget *parent, Qt::Orientation direction = Qt::Horizontal);

    protected:
        void paintEvent(QPaintEvent *event) override;

    private:
        Qt::Orientation way;
};

/// A message on a page: an icon, a title, a text and up to a few buttons.
class Banner : public Card
{
        Q_OBJECT

    public:
        enum Tone { Info, Success, Warning, Danger };

        explicit Banner(QWidget *parent);
        void show(Tone tone, const QString &title, const QString &text);
        /// Adds a button on the right.
        void addButton(QPushButton *button);
        QLabel *titleLabel() const { return title; }
        QLabel *textLabel() const { return body; }

    private:
        IconLabel *mark;
        QLabel *title;
        QLabel *body;
        QBoxLayout *row;
};

/// What a page shows when it has nothing to list: an icon, a title, a text and buttons.
class EmptyState : public QWidget
{
        Q_OBJECT

    public:
        explicit EmptyState(QWidget *parent);
        void setContent(const QString &icon, const QString &title, const QString &text);
        void addButton(QPushButton *button);
        QString titleText() const { return title->text(); }

    private:
        IconLabel *mark;
        QLabel *title;
        QLabel *body;
        QBoxLayout *buttons;
};

/// A group of rows in one card, with a hairline between two rows.
class RowCard : public Card
{
        Q_OBJECT

    public:
        explicit RowCard(QWidget *parent);
        /// Adds @p row below the others.
        void addRow(QWidget *row);
        /// Hides the hairlines beside hidden rows.
        void updateLines();

    protected:
        bool eventFilter(QObject *watched, QEvent *event) override;

    private:
        struct Row {
            QWidget *line;
            QWidget *row;
        };
        QVBoxLayout *column;
        QList<Row> rows;
};

/// One setting: a name and an explanation on the left, the control on the right.
class SettingRow : public QWidget
{
        Q_OBJECT

    public:
        /// Uses @p name as the row's name when it is given, else makes a label.
        explicit SettingRow(QWidget *parent, QLabel *name = nullptr);
        /// Puts @p control at the right edge, or below the text when @p below.
        void setControl(QWidget *control, bool below = false);
        void setHelp(const QString &text);
        QLabel *nameLabel() const { return title; }
        QLabel *helpLabel() const { return help; }

    private:
        QLabel *title;
        QLabel *help;
        QGridLayout *grid;
};

/// A dialog inside the window: a card over a dimmed page. The keyboard focus stays in the card.
class Overlay : public QWidget
{
        Q_OBJECT

    public:
        /// Covers all of @p window. The card is @p width wide when there is room.
        Overlay(QWidget *window, int width);
        /// Put the content here. The column has no margins and no gaps.
        QVBoxLayout *column() const { return content; }
        Card *cardWidget() const { return card; }
        /// Sets the card's size and place again, after its content changed.
        void place();
        /// Counts the height that @p area's content wants, rather than the area's own.
        void setScroll(QScrollArea *area) { scroll = area; }

    signals:
        void escapePressed();

    protected:
        bool eventFilter(QObject *watched, QEvent *event) override;
        bool event(QEvent *event) override;
        bool focusNextPrevChild(bool next) override;
        void showEvent(QShowEvent *event) override;
        void hideEvent(QHideEvent *event) override;
        void paintEvent(QPaintEvent *event) override;
        void keyPressEvent(QKeyEvent *event) override;

    private:
        Card *card;
        QVBoxLayout *content;
        QPointer<QScrollArea> scroll;
        QPointer<QWidget> before;
        int cardWidth;
};

/// Paints the soft shadow of a card over the page.
void paintShadow(QPainter *p, const QRectF &box, qreal radius);

#endif
