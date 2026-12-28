// SPDX-License-Identifier: GPL-3.0-or-later

#include "includes/Sidebar.h"

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QHelpEvent>
#include <QKeyEvent>
#include <QMap>
#include <QPainter>
#include <QStyleOption>
#include <QToolTip>
#include <QVBoxLayout>

#include "includes/icons.h"
#include "includes/translator.h"
#include "includes/uikit.h"

using Theme::color;
using Theme::scaled;


SidebarItem::SidebarItem(QWidget *parent, const QString &icon) : QAbstractButton(parent), mark(icon)
{
    setCheckable(true);
    setFocusPolicy(Qt::StrongFocus);
    setAttribute(Qt::WA_Hover);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    Theme::setType(this, Theme::BodyStrong);
}


bool SidebarItem::event(QEvent *event)
{
    if (event->type() == QEvent::ToolTip && toolTip().isEmpty() && cut) {
        QToolTip::showText(static_cast<QHelpEvent *>(event)->globalPos(), text(), this);
        return true;
    }

    return QAbstractButton::event(event);
}


void SidebarItem::setCount(int count)
{
    if (count != number) {
        number = count;
        update();
    }
}


QSize SidebarItem::sizeHint() const
{
    return QSize(scaled(120), qMax(scaled(28), fontMetrics().height() + 8));
}


void SidebarItem::paintEvent(QPaintEvent *)
{
    QStyleOption option;
    option.initFrom(this);
    QPainter p(this);

    if (isChecked() || isDown() || underMouse()) {
        paintBox(&p, rect(), 8, color(isChecked() || isDown() ? Theme::Active : Theme::Hover), Qt::transparent, 0);
    }

    if (hasFocus() && (option.state & QStyle::State_KeyboardFocusChange)) {
        paintFocusRing(&p, rect(), 8);
    }

    const QColor ink = color(isChecked() ? Theme::Text : Theme::TextSecondary);
    const int px = scaled(16);
    int left = 8;

    if (Icons::has(mark)) {
        Icons::paint(&p, mark, QRect(left, (height() - px) / 2, px, px), ink);
        left += px + 8;
    }

    int right = width() - 8;

    if (number >= 0) {
        const QString shown = QString::number(number);
        p.setFont(Theme::font(Theme::Small));
        p.setPen(color(Theme::TextTertiary));
        p.drawText(QRect(0, 0, right, height()), Qt::AlignVCenter | Qt::AlignRight, shown);
        right -= p.fontMetrics().horizontalAdvance(shown) + 8;
    }

    p.setFont(font());
    p.setPen(ink);
    const QString shown = fontMetrics().elidedText(text(), Qt::ElideRight, right - left);
    cut = shown != text();
    p.drawText(QRect(left, 0, right - left, height()), Qt::AlignVCenter | Qt::AlignLeft, shown);
}


Sidebar::Sidebar(QWidget *parent) : QWidget(parent)
{
    setObjectName("sidebar");
    setFixedWidth(Theme::sideWidth());
    QVBoxLayout *column = new QVBoxLayout(this);
    column->setContentsMargins(12, 0, 12, 12);
    column->setSpacing(0);

    QHBoxLayout *top = new QHBoxLayout;
    top->setContentsMargins(8, 4, 0, 4);
    top->setSpacing(8);
    top->addWidget(new IconLabel(this, "folder"));
    folder = new ElidedLabel(this, Theme::BodyStrong);
    folder->setObjectName("baseFolder");
    top->addWidget(folder, 1);
    searchButton = makeButton(this, ButtonKind::IconOnly, "search");
    searchButton->setObjectName("searchButton");
    top->addWidget(searchButton);
    column->addLayout(top);

    allItem = new SidebarItem(this, "globe");
    runningItem = new SidebarItem(this, "running");
    interruptedItem = new SidebarItem(this, "paused");
    preferencesItem = new SidebarItem(this, "settings");
    helpItem = new SidebarItem(this, "help");
    allItem->setObjectName("sideAll");
    runningItem->setObjectName("sideRunning");
    interruptedItem->setObjectName("sideInterrupted");
    preferencesItem->setObjectName("sidePreferences");
    helpItem->setObjectName("sideHelp");
    preferencesItem->setCheckable(false);
    helpItem->setCheckable(false);
    column->addWidget(allItem);
    column->addWidget(runningItem);
    column->addWidget(interruptedItem);

    // A long list of categories scrolls, so that Preferences and Help stay in view.
    QScrollArea *area = new QScrollArea(this);
    area->setFrameShape(QFrame::NoFrame);
    area->setWidgetResizable(true);
    area->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    area->setFocusPolicy(Qt::NoFocus);
    QWidget *inner = new QWidget;
    inner->setAutoFillBackground(false);
    area->viewport()->setAutoFillBackground(false);
    categories = new QVBoxLayout(inner);
    categories->setContentsMargins(0, 4, 0, 4);
    categories->setSpacing(0);
    categoriesLabel = makeLabel(inner, Theme::SmallStrong, Theme::TextTertiary);
    categoriesLabel->setContentsMargins(8, 0, 8, 0);
    categoriesLabel->setMinimumHeight(scaled(28));
    categories->addWidget(categoriesLabel);
    categories->addStretch(1);
    area->setWidget(inner);
    inner->setAutoFillBackground(false);
    column->addWidget(area, 1);
    column->addWidget(preferencesItem);
    column->addWidget(helpItem);

    const auto list = [this](SidebarItem * item, MirrorFilter::Kind kind) {
        connect(item, &QAbstractButton::clicked, this, [this, item, kind] {
            item->setChecked(true);
            emit filterRequested(MirrorFilter{kind, QString()});
        });
    };
    list(allItem, MirrorFilter::All);
    list(runningItem, MirrorFilter::Running);
    list(interruptedItem, MirrorFilter::Interrupted);
    connect(preferencesItem, &QAbstractButton::clicked, this, &Sidebar::preferencesRequested);
    connect(helpItem, &QAbstractButton::clicked, this, &Sidebar::helpRequested);
    connect(searchButton, &QAbstractButton::clicked, this, &Sidebar::searchRequested);
}


void Sidebar::translateTab()
{
    allItem->setText(cTranslator::translate(_UI_ALL_MIRRORS));
    runningItem->setText(cTranslator::translate(_UI_RUNNING));
    interruptedItem->setText(cTranslator::translate(_UI_INTERRUPTED));
    preferencesItem->setText(cTranslator::translate(_PREF));
    helpItem->setText(cTranslator::translate(_HELP));
    categoriesLabel->setText(QString(cTranslator::translate(_PROJCAT)).remove(':'));
    searchButton->setToolTip(cTranslator::translate(_UI_SEARCH_MIRRORS));
    searchButton->setAccessibleName(cTranslator::translate(_UI_SEARCH_MIRRORS));

    // The build may have no icons, and a button with neither text nor icon cannot be found.
    if (!Icons::has("search")) {
        setButtonKind(searchButton, ButtonKind::Ghost);
        searchButton->setText(cTranslator::translate(_FIND));
    }
}


void Sidebar::setMirrors(const QString &baseDir, const QList<MirrorInfo> &mirrors, const MirrorFilter &filter)
{
    const QString shown = QFileInfo(QDir::cleanPath(baseDir)).fileName();
    folder->setText(shown.isEmpty() ? QDir::toNativeSeparators(baseDir) : shown);
    folder->setToolTip("<span>" + QDir::toNativeSeparators(baseDir).toHtmlEscaped() + "</span>");

    int running = 0;
    int interrupted = 0;
    QMap<QString, int> counts;

    for (const MirrorInfo &m : mirrors) {
        running += MirrorFilter{MirrorFilter::Running, QString()} .takes(m);
        interrupted += m.state == MirrorInfo::Interrupted;
        counts[m.category]++;
    }

    allItem->setCount(int(mirrors.size()));
    runningItem->setCount(running);
    interruptedItem->setCount(interrupted);
    const bool any = !mirrors.isEmpty();
    runningItem->setVisible(any);
    interruptedItem->setVisible(any);
    categoriesLabel->setVisible(any);
    searchButton->setVisible(any);

    // Projects without a category come last.
    QStringList names = counts.keys();

    if (names.removeAll(QString()) > 0) {
        names << QString();
    }

    if (names != shownCategories) {
        for (SidebarItem *old : std::as_const(categoryItems)) {
            old->hide();
            old->deleteLater();
        }

        categoryItems.clear();
        shownCategories = names;

        for (const QString &name : names) {
            SidebarItem *item = new SidebarItem(categoriesLabel->parentWidget(), "folder");
            categories->insertWidget(categories->count() - 1, item);
            categoryItems << item;
            connect(item, &QAbstractButton::clicked, this, [this, item, name] {
                item->setChecked(true);
                emit filterRequested(MirrorFilter{MirrorFilter::Category, name});
            });
            item->show();
        }
    }

    for (int i = 0; i < names.size(); i++) {
        categoryItems.at(i)->setText(names.at(i).isEmpty() ? cTranslator::translate(_UI_NO_CATEGORY) : names.at(i));
        categoryItems.at(i)->setCount(counts.value(names.at(i)));
        categoryItems.at(i)->setChecked(filter.kind == MirrorFilter::Category && filter.category == names.at(i));
    }

    allItem->setChecked(filter.kind == MirrorFilter::All);
    runningItem->setChecked(filter.kind == MirrorFilter::Running);
    interruptedItem->setChecked(filter.kind == MirrorFilter::Interrupted);
}


void Sidebar::focusCurrent()
{
    for (SidebarItem *item : findChildren<SidebarItem *>()) {
        if (item->isChecked() && item->isVisible()) {
            item->setFocus(Qt::ShortcutFocusReason);
            return;
        }
    }

    allItem->setFocus(Qt::ShortcutFocusReason);
}


void Sidebar::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.fillRect(rect(), color(Theme::Canvas));
}


void Sidebar::keyPressEvent(QKeyEvent *event)
{
    if (event->key() == Qt::Key_Down || event->key() == Qt::Key_Up) {
        focusNextPrevChild(event->key() == Qt::Key_Down);
        return;
    }

    QWidget::keyPressEvent(event);
}
