// SPDX-License-Identifier: GPL-3.0-or-later

#include "includes/MirrorHead.h"

#include <QHBoxLayout>
#include <QVBoxLayout>

#include "includes/MirrorsPage.h"
#include "includes/translator.h"
#include "includes/uikit.h"

using Theme::scaled;


MirrorHead::MirrorHead(QWidget *parent) : QWidget(parent)
{
    QVBoxLayout *column = new QVBoxLayout(this);
    column->setContentsMargins(0, 0, 0, 0);
    column->setSpacing(0);

    QWidget *top = new QWidget(this);
    bar = new QHBoxLayout(top);
    bar->setContentsMargins(6, 8, 12, 8);
    bar->setSpacing(8);
    allButton = makeButton(top, ButtonKind::Ghost);
    allButton->setObjectName("allMirrors");
    Theme::setType(allButton, Theme::Body);
    crumb = new ElidedLabel(top, Theme::BodyStrong);
    QHBoxLayout *way = new QHBoxLayout;
    way->setSpacing(2);
    way->addWidget(allButton);
    way->addWidget(new IconLabel(top, "chevron-right"));
    way->addSpacing(6);
    way->addWidget(crumb, 1);
    bar->addLayout(way, 1);
    QWidget *actions = new QWidget(top);
    buttons = new FlowLayout(actions, 8); // so that long words take a second line, not the room of the page
    bar->addWidget(actions);
    top->setMinimumHeight(scaled(44) - 1);
    column->addWidget(top);
    column->addWidget(new Hairline(this));

    QWidget *body = new QWidget(this);
    QVBoxLayout *inner = new QVBoxLayout(body);
    inner->setContentsMargins(16, 16, 16, 16);
    inner->setSpacing(4);
    banner = new Banner(body);
    banner->hide();
    inner->addWidget(banner);
    QHBoxLayout *head = new QHBoxLayout;
    head->setContentsMargins(0, 4, 0, 0);
    head->setSpacing(12);
    title = new ElidedLabel(body, Theme::Title);
    status = new StatusLabel(body);
    status->setObjectName("mirrorStatus");
    head->addWidget(title);
    head->addWidget(status);
    head->addStretch(1);
    inner->addLayout(head);
    address = new ElidedLabel(body, Theme::Mono, Theme::TextSecondary);
    address->setTextInteractionFlags(Qt::TextSelectableByMouse);
    inner->addWidget(address);
    inner->addSpacing(12);

    QWidget *stats = new QWidget(body);
    FlowLayout *flow = new FlowLayout(stats, 12);

    for (int i = 0; i < StatCount; i++) {
        QWidget *cell = new QWidget(stats);
        QVBoxLayout *two = new QVBoxLayout(cell);
        two->setContentsMargins(0, 0, 0, 0);
        two->setSpacing(4);
        names[i] = makeLabel(cell, Theme::Small, Theme::TextSecondary);
        values[i] = makeLabel(cell, Theme::Heading, Theme::Text);
        extras[i] = makeLabel(cell, Theme::Small, Theme::TextTertiary);
        QHBoxLayout *value = new QHBoxLayout;
        value->setSpacing(6);
        value->addWidget(values[i]);
        value->addWidget(extras[i], 0, Qt::AlignBottom);
        value->addStretch(1);
        extras[i]->hide();
        two->addWidget(names[i]);
        two->addLayout(value);
        cells[i] = cell;
        flow->addWidget(cell);
        setStat(Stat(i), QString());
    }

    inner->addWidget(stats);
    inner->addSpacing(12);
    line = new QHBoxLayout;
    line->setSpacing(6);
    inner->addLayout(line);
    column->addWidget(body);
    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Preferred);
    sizeStats();
}


void MirrorHead::sizeStats()
{
    static const int wide[StatCount] = {184, 129, 129, 160, 129, 60};
    static const int narrow[StatCount] = {150, 100, 90, 150, 70, 50};
    const int *widths = width() < scaled(900) ? narrow : wide;

    for (int i = 0; i < StatCount; i++) {
        cells[i]->setMinimumWidth(scaled(widths[i]));
    }
}


void MirrorHead::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    sizeStats();
}


void MirrorHead::translate()
{
    static const int ids[StatCount] = {_LINKSSCANNED, _BYTESSAVED, _FILESWR, _TRRATE, _TIME, _ERRORS};
    allButton->setText(cTranslator::translate(_UI_ALL_MIRRORS));

    for (int i = 0; i < StatCount; i++) {
        QString name = cTranslator::translate(ids[i]);
        names[i]->setText(name.endsWith(':') ? name.chopped(1).trimmed() : name);
    }
}


void MirrorHead::addButton(QPushButton *button)
{
    buttons->addWidget(button);
}


void MirrorHead::setMirror(const QString &name, const QString &url)
{
    if (title->text() != name) {
        title->setText(name);
        crumb->setText(name);
    }

    if (address->text() != url) {
        address->setText(url);
        address->setVisible(!url.isEmpty());
    }
}


void MirrorHead::setState(MirrorInfo::State state)
{
    QString icon, word;
    int tone;
    mirrorStateLook(state, &icon, &word, &tone);
    setState(icon, word, tone);
}


void MirrorHead::setState(const QString &icon, const QString &text, int tone)
{
    if (status->text() != text) {
        status->setStatus(icon, text, Theme::Color(tone));
    }
}


void MirrorHead::setStat(Stat stat, const QString &text, const QString &extra)
{
    const QString shown = text.isEmpty() ? QString("-") : text;

    // The page refreshes ten times a second, and most numbers stay the same.
    if (values[stat]->text() != shown) {
        values[stat]->setText(shown);

        if (stat == Errors) {
            Theme::setTone(values[stat], shown == "-" || shown == "0" ? Theme::Text : Theme::Danger);
        }
    }

    if (extras[stat]->text() != extra) {
        extras[stat]->setText(extra);
        extras[stat]->setVisible(!extra.isEmpty());
    }
}
