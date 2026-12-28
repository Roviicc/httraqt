// SPDX-License-Identifier: GPL-3.0-or-later

#include "includes/uikit.h"

#include <QDialogButtonBox>
#include <QApplication>
#include <QBoxLayout>
#include <QEvent>
#include <QGridLayout>
#include <QHelpEvent>
#include <QKeyEvent>
#include <QPainter>
#include <QPainterPath>
#include <QScrollArea>
#include <QStyle>
#include <QToolTip>

#include "includes/icons.h"


QLabel *makeLabel(QWidget *parent, Theme::Type type, Theme::Color tone, bool wrap)
{
    QLabel *l = new QLabel(parent);
    Theme::setType(l, type);
    Theme::setTone(l, tone);
    l->setTextFormat(Qt::PlainText);
    l->setWordWrap(wrap);
    return l;
}


void setButtonIcon(QPushButton *button, const QString &icon)
{
    const ButtonKind kind = static_cast<ButtonKind>(button->property("buttonKind").toInt());
    const bool strong = kind == ButtonKind::Primary || kind == ButtonKind::Danger;
    button->setIcon(icon.isEmpty() ? QIcon() : Icons::icon(icon, strong ? Theme::OnAccent : Theme::TextSecondary));
}


QPushButton *makeButton(QWidget *parent, ButtonKind kind, const QString &icon)
{
    QPushButton *b = new QPushButton(parent);
    b->setAutoDefault(false);
    b->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    setButtonKind(b, kind);
    setButtonIcon(b, icon);
    return b;
}


void styleButtons(QDialogButtonBox *box)
{
    for (QAbstractButton *b : box->buttons()) {
        const QDialogButtonBox::ButtonRole role = box->buttonRole(b);
        const bool onlyOne = box->buttons().size() == 1;
        setButtonLarge(b);
        setButtonKind(b, role == QDialogButtonBox::AcceptRole || role == QDialogButtonBox::YesRole || onlyOne ? ButtonKind::Primary
                      : role == QDialogButtonBox::HelpRole || role == QDialogButtonBox::ResetRole ? ButtonKind::Ghost : ButtonKind::Outline);
    }
}


ElidedLabel::ElidedLabel(QWidget *parent, Theme::Type type, Theme::Color tone) : QLabel(parent)
{
    Theme::setType(this, type);
    Theme::setTone(this, tone);
    setTextFormat(Qt::PlainText);
    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
}


QSize ElidedLabel::minimumSizeHint() const
{
    return QSize(24, fontMetrics().height() + 4 + contentsMargins().top() + contentsMargins().bottom());
}


QSize ElidedLabel::sizeHint() const
{
    const QMargins m = contentsMargins();
    return QSize(fontMetrics().horizontalAdvance(text()) + 2 + m.left() + m.right(), fontMetrics().height() + 4 + m.top() + m.bottom());
}


void ElidedLabel::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setPen(palette().color(isEnabled() ? QPalette::Active : QPalette::Disabled, QPalette::WindowText));
    QString line = text();
    line.replace('\n', ' ');
    const QRect room = contentsRect();
    p.drawText(room, Qt::AlignVCenter | Qt::AlignLeft, fontMetrics().elidedText(line, Qt::ElideRight, room.width()));
}


bool ElidedLabel::event(QEvent *event)
{
    if (event->type() == QEvent::ToolTip && toolTip().isEmpty()) {
        if (fontMetrics().horizontalAdvance(text()) > contentsRect().width()) {
            QToolTip::showText(static_cast<QHelpEvent *>(event)->globalPos(), text().toHtmlEscaped(), this);
        }

        return true;
    }

    return QLabel::event(event);
}


IconLabel::IconLabel(QWidget *parent, const QString &icon, Theme::Color tone, int side) : QWidget(parent), name(icon), color(tone), px(side)
{
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    setAttribute(Qt::WA_TransparentForMouseEvents);
}


void IconLabel::setIcon(const QString &icon, Theme::Color tone)
{
    name = icon;
    color = tone;
    update();
}


QSize IconLabel::sizeHint() const
{
    return QSize(Theme::scaled(px), Theme::scaled(px));
}


void IconLabel::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    Icons::paint(&p, name, rect(), Theme::color(color));
}


StatusLabel::StatusLabel(QWidget *parent) : QWidget(parent), mark(new IconLabel(this, QString())), word(makeLabel(this))
{
    QHBoxLayout *row = new QHBoxLayout(this);
    row->setContentsMargins(0, 0, 0, 0);
    row->setSpacing(6);
    row->addWidget(mark);
    row->addWidget(word);
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
}


void StatusLabel::setStatus(const QString &icon, const QString &text, Theme::Color tone)
{
    mark->setIcon(icon, tone);
    Theme::setTone(word, tone);
    word->setText(text);
}


Card::Card(QWidget *parent, qreal radius, Theme::Color fill, Theme::Color line)
    : QFrame(parent), round(radius), fillColor(fill), lineColor(line)
{
}


void Card::setFill(Theme::Color fill, Theme::Color line)
{
    fillColor = fill;
    lineColor = line;
    update();
}


void Card::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    paintBox(&p, rect(), round, Theme::color(fillColor), Theme::color(lineColor), Theme::border);
}


FlowLayout::FlowLayout(QWidget *parent, int gap) : QLayout(parent), space(gap)
{
    setContentsMargins(0, 0, 0, 0);
}


FlowLayout::~FlowLayout()
{
    qDeleteAll(items);
}


void FlowLayout::addItem(QLayoutItem *item)
{
    items << item;
}


int FlowLayout::count() const
{
    return int(items.size());
}


QLayoutItem *FlowLayout::itemAt(int index) const
{
    return items.value(index);
}


QLayoutItem *FlowLayout::takeAt(int index)
{
    return index >= 0 && index < items.size() ? items.takeAt(index) : nullptr;
}


bool FlowLayout::hasHeightForWidth() const
{
    return true;
}


int FlowLayout::heightForWidth(int width) const
{
    return place(QRect(0, 0, width, 0), true);
}


void FlowLayout::setGeometry(const QRect &rect)
{
    QLayout::setGeometry(rect);
    place(rect, false);
}


QSize FlowLayout::sizeHint() const
{
    QSize s(0, 0);

    for (const QLayoutItem *item : items) {
        if (!item->isEmpty()) {
            s.rwidth() += (s.isEmpty() ? 0 : space) + item->sizeHint().width();
            s.setHeight(qMax(s.height(), item->sizeHint().height()));
        }
    }

    return s;
}


QSize FlowLayout::minimumSize() const
{
    QSize s;

    for (const QLayoutItem *item : items) {
        if (!item->isEmpty()) {
            s = s.expandedTo(item->minimumSize());
        }
    }

    return s;
}


int FlowLayout::place(const QRect &rect, bool measure) const
{
    int x = rect.x();
    int y = rect.y();
    int high = 0;
    const Qt::LayoutDirection way = parentWidget() != nullptr ? parentWidget()->layoutDirection() : Qt::LeftToRight;

    for (QLayoutItem *item : items) {
        if (item->isEmpty()) {
            continue;
        }

        const QSize size = item->sizeHint().boundedTo(QSize(qMax(1, rect.width()), QLAYOUTSIZE_MAX));

        if (x > rect.x() && x + size.width() > rect.x() + rect.width()) {
            x = rect.x();
            y += high + space;
            high = 0;
        }

        if (!measure) {
            item->setGeometry(QStyle::visualRect(way, rect, QRect(QPoint(x, y), size)));
        }

        x += size.width() + space;
        high = qMax(high, size.height());
    }

    return y + high - rect.y();
}


Chip::Chip(QWidget *parent, const QString &icon) : Card(parent, 999, Theme::Subtle, Theme::Line)
{
    QHBoxLayout *row = new QHBoxLayout(this);
    row->setContentsMargins(10, 2, 2, 2);
    row->setSpacing(6);
    row->addWidget(new IconLabel(this, icon));
    word = makeLabel(this, Theme::SmallStrong);
    row->addWidget(word);
    remove = makeButton(this, ButtonKind::IconOnly, "close");
    row->addWidget(remove);

    if (remove->icon().isNull()) {
        remove->setText(QString(QChar(0x00d7)));
    }

    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    connect(remove, &QPushButton::clicked, this, &Chip::removeClicked);
}


void Chip::setText(const QString &text, const QString &tip, const QString &removeName)
{
    word->setText(word->fontMetrics().elidedText(text, Qt::ElideMiddle, Theme::scaled(220)));
    setToolTip(tip);
    remove->setToolTip(removeName);
    remove->setAccessibleName(removeName);
    updateGeometry();
}


void showSurface(QAbstractScrollArea *view)
{
    QPalette surface = view->palette();
    surface.setBrush(QPalette::Base, Qt::transparent);
    view->setPalette(surface);
    view->viewport()->setAutoFillBackground(false);
}


Hairline::Hairline(QWidget *parent, Qt::Orientation direction) : QWidget(parent), way(direction)
{
    if (way == Qt::Horizontal) {
        setFixedHeight(1);
    } else {
        setFixedWidth(1);
    }

    setAttribute(Qt::WA_TransparentForMouseEvents);
}


void Hairline::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);

    if (way == Qt::Horizontal) {
        p.fillRect(QRectF(0, 1 - Theme::border, width(), Theme::border), Theme::color(Theme::Line));
    } else {
        p.fillRect(QRectF(0, 0, Theme::border, height()), Theme::color(Theme::Line));
    }
}


Banner::Banner(QWidget *parent) : Card(parent, 10, Theme::InfoWash, Theme::InfoWash)
{
    mark = new IconLabel(this, "info", Theme::Info);
    title = makeLabel(this, Theme::BodyStrong, Theme::Text, true);
    body = makeLabel(this, Theme::Body, Theme::Text, true);
    QHBoxLayout *line = new QHBoxLayout(this);
    row = line;
    line->setContentsMargins(12, 10, 12, 10);
    line->setSpacing(8);
    QVBoxLayout *markColumn = new QVBoxLayout;
    markColumn->setContentsMargins(0, 2, 0, 0);
    markColumn->addWidget(mark);
    markColumn->addStretch();
    line->addLayout(markColumn);
    QVBoxLayout *texts = new QVBoxLayout;
    texts->setSpacing(2);
    texts->addWidget(title);
    texts->addWidget(body);
    line->addLayout(texts, 1);
    setAccessibleName("Banner");
}


void Banner::show(Tone tone, const QString &titleText, const QString &text)
{
    static const struct {
        const char *icon;
        Theme::Color ink;
        Theme::Color wash;
    } looks[] = {{"info", Theme::Info, Theme::InfoWash}, {"finished", Theme::Success, Theme::SuccessWash},
        {"warning", Theme::Warning, Theme::WarningWash}, {"failed", Theme::Danger, Theme::DangerWash}
    };
    mark->setIcon(looks[tone].icon, looks[tone].ink);
    setFill(looks[tone].wash, looks[tone].wash);
    Theme::setTone(title, looks[tone].ink);
    title->setText(titleText);
    title->setVisible(!titleText.isEmpty());
    body->setText(text);
    body->setVisible(!text.isEmpty());
    setAccessibleName(titleText);
    setAccessibleDescription(text);
    setVisible(true);
}


void Banner::addButton(QPushButton *button)
{
    row->addWidget(button, 0, Qt::AlignVCenter);
}


EmptyState::EmptyState(QWidget *parent) : QWidget(parent)
{
    mark = new IconLabel(this, QString(), Theme::TextSecondary, 28);
    title = makeLabel(this, Theme::Heading);
    title->setAlignment(Qt::AlignCenter);
    title->setWordWrap(true);
    body = makeLabel(this, Theme::Body, Theme::TextSecondary, true);
    body->setAlignment(Qt::AlignHCenter | Qt::AlignTop);
    body->setMinimumWidth(Theme::scaled(360));
    body->setMaximumWidth(Theme::scaled(360));
    QVBoxLayout *column = new QVBoxLayout(this);
    column->setSpacing(0);
    column->addStretch(1);
    column->addWidget(mark, 0, Qt::AlignHCenter);
    column->addSpacing(12);
    column->addWidget(title, 0);
    column->addSpacing(8);
    column->addWidget(body, 0, Qt::AlignHCenter);
    column->addSpacing(20);
    QHBoxLayout *line = new QHBoxLayout;
    line->setSpacing(8);
    line->addStretch(1);
    line->addStretch(1);
    buttons = line;
    column->addLayout(line);
    column->addStretch(1);
}


void EmptyState::setContent(const QString &icon, const QString &titleText, const QString &text)
{
    mark->setIcon(icon, Theme::TextSecondary);
    title->setText(titleText);
    body->setText(text);
    body->setVisible(!text.isEmpty());
}


void EmptyState::addButton(QPushButton *button)
{
    buttons->insertWidget(buttons->count() - 1, button);
}


RowCard::RowCard(QWidget *parent) : Card(parent, 10, Theme::Raised, Theme::Line), column(new QVBoxLayout(this))
{
    column->setContentsMargins(0, 0, 0, 0);
    column->setSpacing(0);
}


void RowCard::addRow(QWidget *row)
{
    QWidget *line = nullptr;

    if (!rows.isEmpty()) {
        line = new Hairline(this);
        column->addWidget(line);
    }

    column->addWidget(row);
    rows << Row{line, row};
    row->installEventFilter(this);
}


void RowCard::updateLines()
{
    bool above = false;

    for (const Row &r : std::as_const(rows)) {
        const bool shown = !r.row->isHidden();

        if (r.line != nullptr) {
            r.line->setVisible(shown && above);
        }

        above = above || shown;
    }
}


bool RowCard::eventFilter(QObject *watched, QEvent *event)
{
    if (event->type() == QEvent::ShowToParent || event->type() == QEvent::HideToParent) {
        updateLines();
    }

    return Card::eventFilter(watched, event);
}


SettingRow::SettingRow(QWidget *parent, QLabel *name) : QWidget(parent), title(name), grid(new QGridLayout(this))
{
    if (title == nullptr) {
        title = makeLabel(this, Theme::BodyStrong);
    } else {
        title->setParent(this);
        Theme::setType(title, Theme::BodyStrong);
        Theme::setTone(title, Theme::Text);
    }

    title->setWordWrap(true);
    title->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    title->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    help = makeLabel(this, Theme::Small, Theme::TextSecondary, true);
    help->hide();
    grid->setContentsMargins(16, 10, 12, 10);
    grid->setHorizontalSpacing(16);
    grid->setVerticalSpacing(2);
    grid->setColumnStretch(0, 1);
    grid->addWidget(title, 0, 0);
    grid->addWidget(help, 1, 0);
}


void SettingRow::setControl(QWidget *control, bool below)
{
    control->setParent(this);

    if (below) {
        grid->addWidget(control, 2, 0);
        grid->setRowMinimumHeight(2, 0);
        control->show();
        return;
    }

    grid->addWidget(control, 0, 1, 2, 1, Qt::AlignRight | Qt::AlignVCenter);
    control->show();
}


void SettingRow::setHelp(const QString &text)
{
    help->setText(text);
    help->setVisible(!text.isEmpty());
    // Without a help the name stands beside the middle of its control.
    grid->setRowStretch(0, text.isEmpty() ? 1 : 0);
    title->setAlignment(Qt::AlignLeft | (text.isEmpty() ? Qt::AlignVCenter : Qt::AlignBottom));
}


void paintShadow(QPainter *p, const QRectF &box, qreal radius)
{
    // Stacked thin outlines are close to a blur of 44 px that sits 16 px lower, without an effect that copies the page.
    p->save();
    p->setRenderHint(QPainter::Antialiasing);
    p->setPen(Qt::NoPen);
    const int steps = 22;
    const int peak = Theme::isDark() ? 60 : 24;

    for (int i = steps; i > 0; i--) {
        const qreal grow = i * 2;
        QColor c(0, 0, 0, qMax(1, peak * (steps - i) / (steps * 5)));
        p->setBrush(c);
        p->drawRoundedRect(box.adjusted(-grow, -grow + 16, grow, grow + 8), radius + grow, radius + grow);
    }

    p->restore();
}


Overlay::Overlay(QWidget *window, int width) : QWidget(window), card(new Card(this, 12, Theme::Raised, Theme::Line)),
    content(new QVBoxLayout(card)), cardWidth(width)
{
    content->setContentsMargins(0, 0, 0, 0);
    content->setSpacing(0);
    card->installEventFilter(this);
    window->installEventFilter(this);
    setFocusPolicy(Qt::NoFocus);
    hide();
}


void Overlay::place()
{
    setGeometry(parentWidget()->rect());
    const int gap = 24;
    const int wide = qMin(Theme::scaled(cardWidth), width() - 2 * gap);
    content->activate();
    int high = card->sizeHint().height();

    if (content->hasHeightForWidth()) {
        high = content->heightForWidth(wide);
    }

    if (scroll != nullptr && scroll->widget() != nullptr) {
        QWidget *inner = scroll->widget();
        const int want = inner->hasHeightForWidth() ? inner->heightForWidth(wide) : inner->sizeHint().height();
        high += want - scroll->sizeHint().height();
    }

    high = qMin(high, height() - 2 * gap);
    card->setGeometry((width() - wide) / 2, (height() - high) / 2, wide, high);
}


bool Overlay::eventFilter(QObject *watched, QEvent *event)
{
    if (isVisible() && ((watched == parentWidget() && event->type() == QEvent::Resize)
                        || (watched == card && event->type() == QEvent::LayoutRequest))) {
        place();
    }

    return QWidget::eventFilter(watched, event);
}


bool Overlay::event(QEvent *event)
{
    // Nothing behind the card reacts.
    switch (event->type()) {
        case QEvent::MouseButtonPress:
        case QEvent::MouseButtonRelease:
        case QEvent::MouseButtonDblClick:
        case QEvent::Wheel:
        case QEvent::ContextMenu:
            event->accept();
            return true;

        default:
            return QWidget::event(event);
    }
}


bool Overlay::focusNextPrevChild(bool next)
{
    QWidget *from = QApplication::focusWidget();

    if (from == nullptr || !isAncestorOf(from)) {
        from = this;
    }

    for (QWidget *w = next ? from->nextInFocusChain() : from->previousInFocusChain(); w != from;
            w = next ? w->nextInFocusChain() : w->previousInFocusChain()) {
        if (isAncestorOf(w) && w->isVisible() && w->isEnabled() && (w->focusPolicy() & Qt::TabFocus) == Qt::TabFocus && w->focusProxy() == nullptr) {
            w->setFocus(next ? Qt::TabFocusReason : Qt::BacktabFocusReason);
            return true;
        }
    }

    return false;
}


void Overlay::showEvent(QShowEvent *event)
{
    before = QApplication::focusWidget();
    raise();
    place();
    QWidget::showEvent(event);
}


void Overlay::hideEvent(QHideEvent *event)
{
    if (before != nullptr && before->isVisible()) {
        before->setFocus();
    }

    QWidget::hideEvent(event);
}


void Overlay::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.fillRect(rect(), Theme::color(Theme::Scrim));
    paintShadow(&p, card->geometry(), 12);
}


void Overlay::keyPressEvent(QKeyEvent *event)
{
    if (event->key() == Qt::Key_Escape) {
        emit escapePressed();
        return;
    }

    QWidget::keyPressEvent(event);
}
