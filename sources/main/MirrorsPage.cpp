// SPDX-License-Identifier: GPL-3.0-or-later

#include "includes/MirrorsPage.h"

#include <QContextMenuEvent>
#include <QDir>
#include <QEvent>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QKeyEvent>
#include <QLineEdit>
#include <QMenu>
#include <QMouseEvent>
#include <QPainter>
#include <QStackedWidget>
#include <QTableView>
#include <QVBoxLayout>

#include "includes/icons.h"
#include "includes/translator.h"
#include "includes/uikit.h"

using Theme::color;
using Theme::scaled;


static QString text(int id)
{
    return cTranslator::translate(id);
}


// The catalogs hold menu texts with an Alt letter and a key, such as "&Open...\tCtrl+O".
static QString plain(int id)
{
    return text(id).section('\t', 0, 0).remove('&');
}


void mirrorStateLook(MirrorInfo::State state, QString *icon, QString *word, int *tone)
{
    static const struct {
        const char *icon;
        int text;
        Theme::Color tone;
    } looks[] = {
        {"finished", _UI_FINISHED, Theme::Success},
        {"paused", _UI_INTERRUPTED, Theme::Warning},
        {"file", _UI_NOT_STARTED, Theme::TextSecondary},
        {"file", _UI_NO_SETTINGS, Theme::TextSecondary},
        {"running", _UI_RUNNING, Theme::Info},
        {"paused", _UI_PAUSED, Theme::Warning},
        {"clock", _UI_SCHEDULED, Theme::TextSecondary},
    };
    *icon = looks[state].icon;
    *word = text(looks[state].text);
    *tone = looks[state].tone;
}


bool MirrorFilter::takes(const MirrorInfo &mirror) const
{
    switch (kind) {
        case Running:
            return mirror.state == MirrorInfo::Running || mirror.state == MirrorInfo::Paused || mirror.state == MirrorInfo::Scheduled;

        case Interrupted:
            return mirror.state == MirrorInfo::Interrupted;

        case Finished:
            return mirror.state == MirrorInfo::Finished;

        case NoSettings:
            return mirror.state == MirrorInfo::NoSettings;

        case Category:
            return mirror.category == category;

        default:
            return true;
    }
}


void MirrorModel::setMirrors(const QList<MirrorInfo> &list)
{
    // The list reloads often, so keep the rows, and with them the selection, when only their content changed.
    bool same = list.size() == shown.size();

    for (int i = 0; same && i < list.size(); i++) {
        same = list.at(i).dir == shown.at(i).dir;
    }

    if (same) {
        shown = list;

        if (!shown.isEmpty()) {
            emit dataChanged(index(0, 0), index(rowCount() - 1, ColumnCount - 1));
        }

        return;
    }

    beginResetModel();
    shown = list;
    endResetModel();
}


int MirrorModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : int(shown.size());
}


int MirrorModel::columnCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : ColumnCount;
}


QVariant MirrorModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid()) {
        return QVariant();
    }

    const MirrorInfo &m = shown.at(index.row());

    if (role != Qt::DisplayRole && role != Qt::AccessibleTextRole) {
        return QVariant();
    }

    switch (index.column()) {
        case Name:
            return m.name;

        case Url:
            return m.url.isEmpty() ? text(_UI_NO_ADDRESS) : m.moreUrls > 0 ? m.url + " +" + QString::number(m.moreUrls) : m.url;

        case Status: {
            QString icon, word;
            int tone;
            mirrorStateLook(m.state, &icon, &word, &tone);
            return word;
        }

        case Category:
            return m.category.isEmpty() ? text(_UI_NO_CATEGORY) : m.category;

        case LastRun:
            return m.state == MirrorInfo::Running || m.state == MirrorInfo::Paused ? text(_UI_NOW)
                   : m.state == MirrorInfo::Scheduled ? "-" : lastRunText(m.lastRun, QDateTime::currentDateTime());

        case More:
            return role == Qt::AccessibleTextRole ? text(_UI_MORE_ACTIONS) : QString();

        default:
            return QVariant();
    }
}


QVariant MirrorModel::headerData(int section, Qt::Orientation orientation, int role) const
{
    if (orientation != Qt::Horizontal || role != Qt::DisplayRole) {
        return QVariant();
    }

    switch (section) {
        case Name:
            return text(_PROJNAME).remove(':');

        case Url:
            return text(_URL);

        case Status:
            return text(_UI_STATUS);

        case Category:
            return text(_PROJCAT).remove(':');

        case LastRun:
            return text(_UI_LAST_RUN);

        default:
            return QString();
    }
}


namespace
{
// Draws a row of the list. A row reacts as a whole, so the hovered one is looked up in the view.
class RowDelegate : public QStyledItemDelegate
{
    public:
        RowDelegate(MirrorModel *m, QTableView *v) : QStyledItemDelegate(v), model(m), view(v) {}
        QPoint pointer = QPoint(-1, -1);

        void paint(QPainter *p, const QStyleOptionViewItem &option, const QModelIndex &index) const override
        {
            const MirrorInfo &m = model->at(index.row());
            const QModelIndex under = view->indexAt(pointer);
            const bool hover = under.isValid() && under.row() == index.row();
            const bool selected = view->selectionModel()->isRowSelected(index.row(), QModelIndex()) && view->hasFocus();
            QRect r = option.rect;

            if (hover || selected) {
                p->fillRect(r, color(selected ? Theme::Active : Theme::Hover));
            }

            p->save();
            p->setRenderHint(QPainter::Antialiasing);
            p->fillRect(QRectF(r.left(), r.bottom() + 1 - Theme::border, r.width(), Theme::border), color(Theme::Line));

            if (index.column() == MirrorModel::More) {
                const int side = scaled(28);
                const QRect box(r.left() + (r.width() - 8 - side) / 2, r.center().y() - side / 2 + 1, side, side);

                if (hover && under.column() == MirrorModel::More) {
                    paintBox(p, box, 8, color(Theme::Active), Qt::transparent, 0);
                }

                const int px = scaled(16);
                const QRect mark(box.center().x() - px / 2 + 1, box.center().y() - px / 2 + 1, px, px);

                if (Icons::has("more")) {
                    Icons::paint(p, "more", mark, color(Theme::TextSecondary));
                } else {
                    p->setPen(color(Theme::TextSecondary));
                    p->drawText(box, Qt::AlignCenter, QString(QChar(0x22ef)));
                }

                p->restore();
                return;
            }

            Theme::Type type = Theme::Body;
            int tone = Theme::TextSecondary;
            r.adjust(16, 0, 0, 0);

            if (index.column() == MirrorModel::Name) {
                type = Theme::BodyStrong;
                tone = Theme::Text;
            } else if (index.column() == MirrorModel::Url) {
                type = Theme::Mono;
            } else if (index.column() == MirrorModel::Status) {
                QString icon, word;
                mirrorStateLook(m.state, &icon, &word, &tone);
                const int px = scaled(16);

                if (Icons::has(icon)) {
                    Icons::paint(p, icon, QRect(r.left(), r.center().y() - px / 2 + 1, px, px), color(Theme::Color(tone)));
                    r.adjust(px + 6, 0, 0, 0);
                }
            }

            const QFont font = Theme::font(type);
            p->setFont(font);
            p->setPen(color(Theme::Color(tone)));
            const int room = r.width() - 4;
            p->drawText(QRect(r.left(), r.top(), room, r.height()), Qt::AlignVCenter | Qt::AlignLeft | Qt::TextSingleLine,
                        QFontMetrics(font).elidedText(index.data().toString(), Qt::ElideRight, room));
            p->restore();
        }

        bool helpEvent(QHelpEvent *event, QAbstractItemView *v, const QStyleOptionViewItem &option, const QModelIndex &index) override
        {
            Q_UNUSED(option);

            if (event->type() == QEvent::ToolTip && index.isValid()) {
                const MirrorInfo &m = model->at(index.row());
                const QString tip = index.column() == MirrorModel::Name ? QDir::toNativeSeparators(m.dir)
                                    : index.column() == MirrorModel::Url ? m.url : QString();
                v->setToolTip(tip.isEmpty() ? QString() : "<span>" + tip.toHtmlEscaped() + "</span>");
            }

            return false;
        }

    private:
        MirrorModel *model;
        QTableView *view;
};

// What a dragged address turns the page into.
class DropPage : public QWidget
{
    public:
        explicit DropPage(QWidget *parent) : QWidget(parent), mark(new IconLabel(this, "link", Theme::TextAccent, 28)),
            title(makeLabel(this, Theme::Heading, Theme::TextAccent)), address(new ElidedLabel(this, Theme::Mono))
        {
            address->setAlignment(Qt::AlignCenter);
            address->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
            QVBoxLayout *column = new QVBoxLayout(this);
            column->setContentsMargins(24, 24, 24, 24);
            column->addStretch();
            column->addWidget(mark, 0, Qt::AlignHCenter);
            column->addWidget(title, 0, Qt::AlignHCenter);
            column->addWidget(address, 0, Qt::AlignHCenter);
            column->addStretch();
        }

        void showAddress(const QString &to)
        {
            title->setText(text(_UI_DROP_START));
            address->setText(to);
        }

    protected:
        void paintEvent(QPaintEvent *) override
        {
            QPainter p(this);
            paintBox(&p, rect().adjusted(8, 8, -8, -8), 8, color(Theme::AccentWash), color(Theme::Focus), 2);
        }

    private:
        IconLabel *mark;
        QLabel *title;
        ElidedLabel *address;
};
}


MirrorsPage::MirrorsPage(QWidget *parent) : QWidget(parent), model(new MirrorModel(this))
{
    setObjectName("mirrorsPage");
    QVBoxLayout *column = new QVBoxLayout(this);
    column->setContentsMargins(0, 0, 0, 0);
    column->setSpacing(0);

    QWidget *bar = new QWidget(this);
    QHBoxLayout *top = new QHBoxLayout(bar);
    top->setContentsMargins(16, 8, 12, 8);
    top->setSpacing(8);
    titleLabel = new ElidedLabel(bar, Theme::BodyStrong);
    titleLabel->setObjectName("mirrorsTitle");
    searchEdit = new QLineEdit(bar);
    searchEdit->setObjectName("searchEdit");
    searchEdit->setMaximumHeight(scaled(28));
    searchEdit->setFixedWidth(scaled(264));
    searchEdit->setClearButtonEnabled(false);
    searchEdit->hide();
    filterButton = makeButton(bar, ButtonKind::Ghost, "filter");
    filterButton->setObjectName("filterButton");
    newButton = makeButton(bar, ButtonKind::Primary, "plus");
    newButton->setObjectName("newMirrorButton");
    top->addWidget(titleLabel, 1);
    top->addWidget(searchEdit);
    top->addWidget(filterButton);
    top->addWidget(newButton);
    bar->setMinimumHeight(scaled(44) - 1);
    column->addWidget(bar);
    column->addWidget(new Hairline(this));

    stack = new QStackedWidget(this);
    column->addWidget(stack, 1);

    table = new QTableView(stack);
    table->setObjectName("mirrorTable");
    table->setModel(model);
    RowDelegate *rows = new RowDelegate(model, table);
    table->setItemDelegate(rows);
    table->setShowGrid(false);
    table->setFrameShape(QFrame::NoFrame);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::SingleSelection);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    table->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    table->setTabKeyNavigation(false);
    table->setMouseTracking(true);
    table->verticalHeader()->hide();
    table->verticalHeader()->setSectionResizeMode(QHeaderView::Fixed);
    table->horizontalHeader()->setSectionsClickable(false);
    table->horizontalHeader()->setHighlightSections(false);
    table->horizontalHeader()->setMinimumSectionSize(24);
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::Fixed);
    table->horizontalHeader()->setFixedHeight(scaled(32));
    showSurface(table);
    table->installEventFilter(this);
    table->viewport()->installEventFilter(this);
    stack->addWidget(table);

    first = new EmptyState(stack);
    firstNew = makeButton(first, ButtonKind::Primary, "plus");
    firstOpen = makeButton(first);
    first->addButton(firstNew);
    first->addButton(firstOpen);
    stack->addWidget(first);
    noMatch = new EmptyState(stack);
    clearButton = makeButton(noMatch);
    clearButton->setObjectName("clearSearch");
    noMatch->addButton(clearButton);
    stack->addWidget(noMatch);
    noBase = new EmptyState(stack);
    pathButton = makeButton(noBase, ButtonKind::Primary);
    retryButton = makeButton(noBase);
    noBase->addButton(pathButton);
    noBase->addButton(retryButton);
    stack->addWidget(noBase);
    drop = new DropPage(stack);
    stack->addWidget(drop);

    connect(newButton, &QPushButton::clicked, this, &MirrorsPage::newRequested);
    connect(firstNew, &QPushButton::clicked, this, &MirrorsPage::newRequested);
    connect(firstOpen, &QPushButton::clicked, this, &MirrorsPage::openRequested);
    connect(pathButton, &QPushButton::clicked, this, &MirrorsPage::pathRequested);
    connect(retryButton, &QPushButton::clicked, this, &MirrorsPage::retryRequested);
    connect(clearButton, &QPushButton::clicked, this, [this] {
        searchEdit->clear();
        searchEdit->hide();
        setFilter(MirrorFilter());
    });
    connect(searchEdit, &QLineEdit::textChanged, this, &MirrorsPage::refill);
    searchEdit->installEventFilter(this);
    connect(filterButton, &QPushButton::clicked, this, [this] {
        QMenu menu(this);

        for (const auto &choice : {std::make_pair(MirrorFilter::All, _UI_ALL_MIRRORS), std::make_pair(MirrorFilter::Running, _UI_RUNNING),
                                   std::make_pair(MirrorFilter::Interrupted, _UI_INTERRUPTED), std::make_pair(MirrorFilter::Finished, _UI_FINISHED),
                                   std::make_pair(MirrorFilter::NoSettings, _UI_NO_SETTINGS)}) {
            QAction *act = menu.addAction(text(choice.second));
            act->setCheckable(true);
            act->setChecked(shownFilter.kind == choice.first);
            connect(act, &QAction::triggered, this, [this, kind = choice.first] {
                setFilter(MirrorFilter{kind, QString()});
            });
        }

        menu.exec(filterButton->mapToGlobal(QPoint(0, filterButton->height() + 4)));
    });
    connect(table, &QTableView::customContextMenuRequested, this, [this](const QPoint & pos) {
        const QModelIndex at = table->indexAt(pos);

        if (at.isValid()) {
            popupFor(at.row(), table->viewport()->mapToGlobal(pos));
        }
    });
    table->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(table, &QTableView::clicked, this, [this](const QModelIndex & at) {
        if (at.column() == MirrorModel::More) {
            const QRect cell = table->visualRect(at);
            popupFor(at.row(), table->viewport()->mapToGlobal(cell.bottomLeft()));
        } else {
            emit actionRequested(Show, model->at(at.row()).dir);
        }
    });
}


void MirrorsPage::translateTab()
{
    const QString newText = plain(_NEWPROJECT);
    newButton->setText(newText);
    firstNew->setText(newText);
    firstOpen->setText(plain(_OPENPROJ));
    filterButton->setText(text(_UI_FILTER));
    searchEdit->setPlaceholderText(text(_UI_SEARCH_MIRRORS));
    searchEdit->setAccessibleName(text(_UI_SEARCH_MIRRORS));
    clearButton->setText(text(_UI_CLEAR_SEARCH));
    pathButton->setText(text(_SELECTPATH));
    retryButton->setText(text(_UI_TRY_AGAIN));
    first->setContent("globe", text(_G30), text(_UI_FIRST_RUN));
    table->setAccessibleName(text(_UI_ALL_MIRRORS));
    refill();
    sizeColumns();
}


void MirrorsPage::reload(const QString &baseDir, const std::optional<MirrorInfo> &running)
{
    base = baseDir;
    missing = !baseDir.isEmpty() && !QDir(baseDir).exists();
    all = listMirrors(baseDir);

    if (running) {
        const QString dir = QDir::cleanPath(running->dir);
        all.erase(std::remove_if(all.begin(), all.end(), [&dir](const MirrorInfo & m) {
            return QDir::cleanPath(m.dir) == dir;
        }), all.end());
        all.prepend(*running);
    }

    // A category whose last project went away leaves an empty list behind.
    if (shownFilter.kind == MirrorFilter::Category
            && std::none_of(all.cbegin(), all.cend(), [this](const MirrorInfo & m) {
    return shownFilter.takes(m);
    })) {
        shownFilter = MirrorFilter();
        emit filterChanged();
    }

    refill();
}


void MirrorsPage::setFilter(const MirrorFilter &filter)
{
    if (!(filter == shownFilter)) {
        shownFilter = filter;
        emit filterChanged();
    }

    refill();
}


void MirrorsPage::startSearch()
{
    searchEdit->show();
    searchEdit->setFocus(Qt::ShortcutFocusReason);
    searchEdit->selectAll();
}


QString MirrorsPage::filterTitle() const
{
    switch (shownFilter.kind) {
        case MirrorFilter::Running:
            return text(_UI_RUNNING);

        case MirrorFilter::Interrupted:
            return text(_UI_INTERRUPTED);

        case MirrorFilter::Finished:
            return text(_UI_FINISHED);

        case MirrorFilter::NoSettings:
            return text(_UI_NO_SETTINGS);

        case MirrorFilter::Category:
            return shownFilter.category.isEmpty() ? text(_UI_NO_CATEGORY) : shownFilter.category;

        default:
            return text(_UI_ALL_MIRRORS);
    }
}


void MirrorsPage::refill()
{
    const QString wanted = searchEdit->text().trimmed();
    QList<MirrorInfo> list;

    for (const MirrorInfo &m : std::as_const(all)) {
        if (shownFilter.takes(m) && mirrorMatches(m, wanted)) {
            list << m;
        }
    }

    model->setMirrors(list);
    titleLabel->setText(filterTitle());
    const bool any = !all.isEmpty();
    filterButton->setVisible(any);
    newButton->setVisible(any);

    if (!any) {
        searchEdit->hide();
    }

    if (missing) {
        noBase->setContent("folder", text(_UI_BASE_MISSING), text(_UI_BASE_MISSING_HELP).arg(QDir::toNativeSeparators(base)));
        stack->setCurrentWidget(noBase);
    } else if (!any) {
        stack->setCurrentWidget(first);
    } else if (list.isEmpty()) {
        noMatch->setContent("search", wanted.isEmpty() ? text(_UI_NO_MIRRORS_HERE) : text(_UI_NO_MATCH).arg(wanted),
                            wanted.isEmpty() ? QString() : text(_UI_NO_MATCH_HELP));
        clearButton->setText(text(wanted.isEmpty() ? _UI_SHOW_ALL : _UI_CLEAR_SEARCH));
        stack->setCurrentWidget(noMatch);
    } else {
        stack->setCurrentWidget(table);
    }
}


void MirrorsPage::showDrop(const QString &address)
{
    if (address.isEmpty()) {
        refill();
        return;
    }

    static_cast<DropPage *>(drop)->showAddress(address);
    stack->setCurrentWidget(drop);
}


void MirrorsPage::sizeColumns()
{
    table->verticalHeader()->setDefaultSectionSize(scaled(44));
    table->horizontalHeader()->setFixedHeight(scaled(32));
    const int room = table->viewport()->width() > 100 ? table->viewport()->width() : width();
    const QFontMetrics fm(Theme::font(Theme::Body));
    int longest = 0;

    for (int state = MirrorInfo::Finished; state <= MirrorInfo::Scheduled; state++) {
        QString icon, word;
        int tone;
        mirrorStateLook(MirrorInfo::State(state), &icon, &word, &tone);
        longest = qMax(longest, fm.horizontalAdvance(word));
    }

    const int status = qMax(scaled(148), longest + scaled(16) + 6 + 24);
    const int other = scaled(136);
    const int more = scaled(28) + 8;
    // A narrow window drops the columns that matter least.
    const bool showCategory = room - status - 2 * other - more >= scaled(360);
    const bool showUrl = room - status - other - more >= scaled(280);
    table->setColumnHidden(MirrorModel::Category, !showCategory);
    table->setColumnHidden(MirrorModel::Url, !showUrl);
    const int rest = qMax(120, room - status - other - more - (showCategory ? other : 0));
    table->setColumnWidth(MirrorModel::Name, showUrl ? rest / 2 : rest);
    table->setColumnWidth(MirrorModel::Url, rest - rest / 2);
    table->setColumnWidth(MirrorModel::Status, status);
    table->setColumnWidth(MirrorModel::Category, other);
    table->setColumnWidth(MirrorModel::LastRun, other);
    table->setColumnWidth(MirrorModel::More, more);
}


void MirrorsPage::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    sizeColumns();
}


void MirrorsPage::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    sizeColumns();
}


bool MirrorsPage::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == searchEdit && event->type() == QEvent::KeyPress && static_cast<QKeyEvent *>(event)->key() == Qt::Key_Escape) {
        searchEdit->clear();
        searchEdit->hide();
        table->setFocus();
        return true;
    }

    if (watched == table->viewport()) {
        RowDelegate *rows = static_cast<RowDelegate *>(table->itemDelegate());

        if (event->type() == QEvent::Resize) {
            sizeColumns();
        } else if (event->type() == QEvent::MouseMove) {
            rows->pointer = static_cast<QMouseEvent *>(event)->position().toPoint();
            table->viewport()->update();
        } else if (event->type() == QEvent::Leave) {
            rows->pointer = QPoint(-1, -1);
            table->viewport()->update();
        }
    }

    if (watched == table && (event->type() == QEvent::KeyPress || event->type() == QEvent::ContextMenu)) {
        const int row = table->currentIndex().row();
        const bool fromKey = event->type() == QEvent::ContextMenu
                             && static_cast<QContextMenuEvent *>(event)->reason() == QContextMenuEvent::Keyboard;
        const int key = event->type() == QEvent::KeyPress ? static_cast<QKeyEvent *>(event)->key() : 0;

        if (row >= 0 && (key == Qt::Key_Return || key == Qt::Key_Enter)) {
            emit actionRequested(Show, model->at(row).dir);
            return true;
        }

        if (row >= 0 && key == Qt::Key_Delete) {
            emit actionRequested(Delete, model->at(row).dir);
            return true;
        }

        if (row >= 0 && fromKey) {
            popupFor(row, table->viewport()->mapToGlobal(table->visualRect(table->currentIndex()).bottomLeft()));
            return true;
        }
    }

    return QWidget::eventFilter(watched, event);
}


QMenu *MirrorsPage::rowMenu(const MirrorInfo &mirror)
{
    QMenu *menu = new QMenu(this);
    menu->setObjectName("rowMenu");
    const auto add = [&](Action action, const char *icon, const QString & label, bool enabled = true) {
        QAction *act = menu->addAction(Icons::icon(icon, action == Delete ? Theme::Danger : Theme::TextSecondary), label);
        act->setEnabled(enabled);
        act->setData(int(action));
        connect(act, &QAction::triggered, this, [this, action, dir = mirror.dir] {
            emit actionRequested(action, dir);
        });
    };
    const bool busy = MirrorFilter{MirrorFilter::Running, QString()} .takes(mirror);
    const bool cache = mirror.state == MirrorInfo::Finished || mirror.state == MirrorInfo::Interrupted;

    if (busy) {
        add(Show, "running", text(_UI_SHOW_PROGRESS));
    } else {
        if (mirror.state == MirrorInfo::Interrupted) {
            add(Continue, "play", text(_UI_CONTINUE));
        }

        if (cache) {
            add(Update, "refresh", text(_UI_UPDATE));
        } else {
            add(Update, "play", text(_UI_SET_UP));
        }
    }

    add(Browse, "globe", text(_BROWSEWEBSITE), mirror.lastRun.isValid());
    add(OpenFolder, "folder-open", text(_UI_OPEN_FOLDER));
    add(ModifyOptions, "settings", text(_MODIFYOPT), mirror.state != MirrorInfo::NoSettings);
    add(ViewLog, "log", text(_VIEW_LOG), mirror.lastRun.isValid());
    menu->addSeparator();
    add(Delete, "trash", plain(_DELPROJ), !busy);
    menu->setProperty("dangerText", plain(_DELPROJ));
    return menu;
}


void MirrorsPage::popupFor(int row, const QPoint &globalPos)
{
    QMenu *menu = rowMenu(model->at(row));
    menu->exec(globalPos);
    menu->deleteLater();
}
