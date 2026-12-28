// SPDX-License-Identifier: GPL-3.0-or-later

#include "includes/SettingsFrame.h"

#include <QHBoxLayout>
#include <QLineEdit>
#include <QScrollArea>
#include <QVBoxLayout>

#include "includes/Sidebar.h"
#include "includes/icons.h"
#include "includes/uikit.h"

using Theme::scaled;


SettingsFrame::SettingsFrame(QWidget *parent) : Card(parent, 0, Theme::Canvas, Theme::Canvas)
{
    QHBoxLayout *all = new QHBoxLayout(this);
    all->setContentsMargins(0, 8, 8, 8);
    all->setSpacing(0);

    // On a low screen the list scrolls too.
    QScrollArea *side = new QScrollArea(this);
    side->setFrameShape(QFrame::NoFrame);
    side->setWidgetResizable(true);
    side->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    side->setFocusPolicy(Qt::NoFocus);
    side->setFixedWidth(Theme::sideWidth());
    QWidget *inner = new QWidget;
    list = new QVBoxLayout(inner);
    list->setContentsMargins(12, 0, 12, 0);
    list->setSpacing(2);
    backButton = makeButton(inner, ButtonKind::Ghost, "chevron-left");
    backButton->setObjectName("backButton");
    list->addWidget(backButton, 0, Qt::AlignLeft);
    searchEdit = new QLineEdit(inner);
    searchEdit->setObjectName("searchOptions");
    searchEdit->addAction(Icons::icon("search", Theme::TextSecondary), QLineEdit::TrailingPosition);
    searchEdit->hide();
    list->addSpacing(4);
    list->addWidget(searchEdit);
    list->addSpacing(4);
    list->addStretch(1);
    side->setWidget(inner);
    inner->setAutoFillBackground(false);
    side->viewport()->setAutoFillBackground(false);
    all->addWidget(side);

    Card *card = new Card(this, 12, Theme::Surface, Theme::Line);
    all->addWidget(card, 1);
    sheet = new QVBoxLayout(card);
    sheet->setContentsMargins(1, 1, 1, 1);
    sheet->setSpacing(0);
    QWidget *top = new QWidget(card);
    top->setMinimumHeight(scaled(44) - 1);
    QHBoxLayout *path = new QHBoxLayout(top);
    path->setContentsMargins(16, 8, 16, 8);
    path->setSpacing(8);
    pathFirst = new ElidedLabel(top, Theme::Body, Theme::TextSecondary);
    pathMark = new IconLabel(top, "chevron-right");
    pathSecond = makeLabel(top, Theme::BodyStrong);
    path->addWidget(pathFirst);
    path->addWidget(pathMark);
    path->addWidget(pathSecond);
    path->addStretch(1);
    sheet->addWidget(top);
    sheet->addWidget(new Hairline(card));

    scroll = new QScrollArea(card);
    scroll->setObjectName("pageScroll");
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setWidgetResizable(true);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    scroll->setFocusPolicy(Qt::NoFocus);
    scroll->setMinimumWidth(scaled(420));
    QWidget *page = new QWidget;
    QHBoxLayout *middle = new QHBoxLayout(page);
    middle->setContentsMargins(24, 28, 24, 28);
    QWidget *body = new QWidget(page);
    body->setMaximumWidth(scaled(660));
    column = new QVBoxLayout(body);
    column->setContentsMargins(0, 0, 0, 0);
    column->setSpacing(0);
    middle->addStretch(1);
    middle->addWidget(body, 1000);
    middle->addStretch(1);
    scroll->setWidget(page);
    page->setAutoFillBackground(false);
    scroll->viewport()->setAutoFillBackground(false);
    sheet->addWidget(scroll, 1);
}


void SettingsFrame::addGroup(const QString &name)
{
    QLabel *label = makeLabel(list->parentWidget(), Theme::Small, Theme::TextSecondary);
    label->setText(name);
    label->setContentsMargins(8, 8, 8, 2);
    list->insertWidget(list->count() - 1, label);
}


SidebarItem *SettingsFrame::addPage(const QString &icon, const QString &name)
{
    SidebarItem *item = new SidebarItem(list->parentWidget(), icon);
    item->setText(name);
    item->setAccessibleName(name);
    item->setAutoExclusive(true); // so that the arrow keys go from page to page
    const int n = int(items.size());
    items << item;
    list->insertWidget(list->count() - 1, item);
    connect(item, &SidebarItem::clicked, this, [this, n] {
        emit pageRequested(n);
    });
    return item;
}


void SettingsFrame::setCurrent(int n)
{
    for (SidebarItem *item : std::as_const(items)) { // an exclusive button cannot be switched off by itself
        item->setAutoExclusive(false);
        item->setChecked(n >= 0 && item == items[n]);
        item->setAutoExclusive(true);
    }
}


void SettingsFrame::setPath(const QString &first, const QString &second)
{
    pathFirst->setText(first);
    pathFirst->setVisible(!first.isEmpty());
    pathMark->setVisible(!first.isEmpty());
    pathSecond->setText(second);
}


QHBoxLayout *SettingsFrame::addFooter()
{
    sheet->addWidget(new Hairline(this));
    QHBoxLayout *footer = new QHBoxLayout;
    footer->setContentsMargins(16, 12, 16, 12);
    footer->setSpacing(8);
    sheet->addLayout(footer);
    return footer;
}
