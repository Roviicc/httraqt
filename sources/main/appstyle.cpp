// SPDX-License-Identifier: GPL-3.0-or-later

#include "includes/appstyle.h"

#include <QAbstractButton>
#include <QAbstractItemView>
#include <QAbstractScrollArea>
#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QDateTime>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QMenuBar>
#include <QPainter>
#include <QPainterPath>
#include <QPlainTextEdit>
#include <QProgressBar>
#include <QPushButton>
#include <QRadioButton>
#include <QScrollBar>
#include <QStyleOption>
#include <QTabBar>
#include <QTabWidget>
#include <QTextEdit>
#include <QTimer>
#include <QVariantAnimation>

#include "includes/icons.h"
#include "includes/theme.h"

using Theme::color;
using Theme::scaled;

namespace
{
const char kindKey[] = "buttonKind";
const char largeKey[] = "buttonLarge";
const char switchKey[] = "switchRow";
const char errorKey[] = "fieldError";

ButtonKind kindOf(const QWidget *w)
{
    return w != nullptr ? static_cast<ButtonKind>(w->property(kindKey).toInt()) : ButtonKind::Outline;
}

bool isSwitch(const QWidget *w)
{
    return w != nullptr && w->property(switchKey).toBool();
}

QColor mix(const QColor &a, const QColor &b, qreal t)
{
    return QColor::fromRgbF(a.redF() + (b.redF() - a.redF()) * t, a.greenF() + (b.greenF() - a.greenF()) * t,
                            a.blueF() + (b.blueF() - a.blueF()) * t, a.alphaF() + (b.alphaF() - a.alphaF()) * t);
}

QColor clear(Theme::Color c)
{
    QColor q = color(c);
    q.setAlpha(0);
    return q;
}

// The focus ring shows for the keyboard only, so a click leaves no ring behind.
bool keyboardFocus(const QStyleOption *o)
{
    return (o->state & QStyle::State_HasFocus) && (o->state & QStyle::State_KeyboardFocusChange);
}

bool isInput(const QWidget *w)
{
    return qobject_cast<const QTextEdit *>(w) != nullptr || qobject_cast<const QPlainTextEdit *>(w) != nullptr;
}
}


void setButtonKind(QAbstractButton *button, ButtonKind kind)
{
    button->setProperty(kindKey, int(kind));
    button->updateGeometry();
    button->update();
}


void setButtonLarge(QAbstractButton *button)
{
    button->setProperty(largeKey, true);
    button->updateGeometry();
}


void setSwitch(QAbstractButton *box)
{
    box->setProperty(switchKey, true);
    box->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    box->updateGeometry();
}


void setFieldError(QWidget *field, bool error)
{
    if (field->property(errorKey).toBool() != error) {
        field->setProperty(errorKey, error);
        field->update();
    }
}


void paintBox(QPainter *p, const QRectF &rect, qreal radius, const QColor &fill, const QColor &line, qreal width)
{
    p->save();
    p->setRenderHint(QPainter::Antialiasing);
    const qreal half = line.alpha() == 0 ? 0 : width / 2;
    p->setPen(half > 0 ? QPen(line, width) : QPen(Qt::NoPen));
    p->setBrush(fill.alpha() > 0 ? QBrush(fill) : QBrush(Qt::NoBrush));
    const QRectF r = rect.adjusted(half, half, -half, -half);
    const qreal round = qMin(radius, qMin(r.width(), r.height()) / 2);
    p->drawRoundedRect(r, round, round);
    p->restore();
}


void paintFocusRing(QPainter *p, const QRectF &rect, qreal radius)
{
    paintBox(p, rect, radius, Qt::transparent, color(Theme::Focus), 2);
}


AppStyle::AppStyle() : QProxyStyle("Fusion")
{
}


qreal AppStyle::fade(const QWidget *w, const char *what, bool on) const
{
    if (w == nullptr) {
        return on ? 1 : 0;
    }

    QWidget *target = const_cast<QWidget *>(w);
    QVariantAnimation *a = target->findChild<QVariantAnimation *>(what, Qt::FindDirectChildrenOnly);

    if (a == nullptr) {
        if (Theme::reducedMotion() || !w->isVisible()) {
            return on ? 1 : 0;
        }

        a = new QVariantAnimation(target);
        a->setObjectName(what);
        a->setDuration(Theme::fastMs);
        a->setEasingCurve(QEasingCurve::OutCubic);
        a->setStartValue(0.0);
        a->setEndValue(1.0);
        a->setDirection(on ? QAbstractAnimation::Forward : QAbstractAnimation::Backward);
        a->setCurrentTime(on ? Theme::fastMs : 0);
        connect(a, &QVariantAnimation::valueChanged, target, qOverload<>(&QWidget::update));
        return on ? 1 : 0;
    }

    const QAbstractAnimation::Direction want = on ? QAbstractAnimation::Forward : QAbstractAnimation::Backward;

    if (a->direction() != want) {
        a->setDirection(want);

        if (a->state() != QAbstractAnimation::Running) {
            a->start();
        }
    }

    // A finished animation rewinds on start(), so read the end it stands for.
    return a->state() == QAbstractAnimation::Running ? a->currentValue().toReal() : (on ? 1 : 0);
}


void AppStyle::polish(QWidget *w)
{
    QProxyStyle::polish(w);

    if (qobject_cast<QAbstractButton *>(w) || qobject_cast<QComboBox *>(w) || qobject_cast<QTabBar *>(w)
            || qobject_cast<QScrollBar *>(w) || qobject_cast<QLineEdit *>(w)) {
        w->setAttribute(Qt::WA_Hover);
    }

    if (qobject_cast<QMenu *>(w)) {
        // Room for the round corners. Without a compositor the corners show the desktop's colour.
        w->setAttribute(Qt::WA_TranslucentBackground);
        w->setWindowFlag(Qt::FramelessWindowHint);
        w->setWindowFlag(Qt::NoDropShadowWindowHint);
    }

    if (isInput(w)) {
        // The frame fills the field, so that its round corners stay whole.
        static_cast<QAbstractScrollArea *>(w)->viewport()->setAutoFillBackground(false);
    }

    // The text keeps the weight that the design gives labels of controls.
    if ((qobject_cast<QPushButton *>(w) || qobject_cast<QTabBar *>(w)) && !w->property("textStyle").isValid()) {
        Theme::setType(w, Theme::BodyStrong);
    }

    if (QHeaderView *header = qobject_cast<QHeaderView *>(w)) {
        Theme::setType(header, Theme::SmallStrong);
    }
}


void AppStyle::polish(QPalette &)
{
    // Theme sets the palette.
}


void AppStyle::polish(QApplication *app)
{
    QProxyStyle::polish(app);
}


void AppStyle::unpolish(QWidget *w)
{
    QProxyStyle::unpolish(w);
}


void AppStyle::unpolish(QApplication *app)
{
    QProxyStyle::unpolish(app);
}


QIcon AppStyle::standardIcon(StandardPixmap id, const QStyleOption *option, const QWidget *w) const
{
    static const struct {
        StandardPixmap id;
        const char *icon;
        Theme::Color tone;
    } icons[] = {{SP_MessageBoxQuestion, "help", Theme::TextAccent}, {SP_MessageBoxInformation, "info", Theme::Info},
        {SP_MessageBoxWarning, "warning", Theme::Warning}, {SP_MessageBoxCritical, "failed", Theme::Danger}
    };

    for (const auto &i : icons) {
        if (i.id == id && Icons::has(i.icon)) {
            return Icons::icon(i.icon, i.tone);
        }
    }

    return QProxyStyle::standardIcon(id, option, w);
}


int AppStyle::pixelMetric(PixelMetric metric, const QStyleOption *option, const QWidget *w) const
{
    switch (metric) {
        case PM_ButtonIconSize:
        case PM_SmallIconSize:
        case PM_ListViewIconSize:
        case PM_TabBarIconSize:
        case PM_IndicatorWidth:
        case PM_IndicatorHeight:
        case PM_ExclusiveIndicatorWidth:
        case PM_ExclusiveIndicatorHeight:
            return scaled(16);

        case PM_MessageBoxIconSize:
            return scaled(24);

        case PM_CheckBoxLabelSpacing:
        case PM_RadioButtonLabelSpacing:
            return 8;

        case PM_ScrollBarExtent:
            return 12;

        case PM_ScrollBarSliderMin:
            return 32;

        case PM_ButtonShiftHorizontal:
        case PM_ButtonShiftVertical:
        case PM_ButtonDefaultIndicator:
        case PM_FocusFrameHMargin:
        case PM_MenuBarPanelWidth:
        case PM_MenuPanelWidth:
        case PM_TabBarBaseHeight:
        case PM_TabBarBaseOverlap:
        case PM_TabBarTabShiftVertical:
        case PM_TabBarTabShiftHorizontal:
        case PM_TabBarTabOverlap:
            return 0;

        case PM_DefaultFrameWidth:
            return isInput(w) || qobject_cast<const QComboBox *>(w) != nullptr ? 1 : 0;

        case PM_MenuHMargin:
        case PM_MenuVMargin:
            return 5;

        case PM_MenuBarHMargin:
            return 8;

        case PM_MenuBarVMargin:
            return 0;

        case PM_MenuBarItemSpacing:
            return 0;

        case PM_LayoutHorizontalSpacing:
        case PM_LayoutVerticalSpacing:
            return 8;

        case PM_LayoutLeftMargin:
        case PM_LayoutRightMargin:
        case PM_LayoutTopMargin:
        case PM_LayoutBottomMargin:
            return w != nullptr && w->isWindow() ? 20 : 12;

        case PM_ToolTipLabelFrameWidth:
            return 7;

        case PM_ScrollView_ScrollBarOverlap:
        case PM_ScrollView_ScrollBarSpacing:
            return 0;

        default:
            return QProxyStyle::pixelMetric(metric, option, w);
    }
}


int AppStyle::styleHint(StyleHint hint, const QStyleOption *option, const QWidget *w, QStyleHintReturn *data) const
{
    switch (hint) {
        case SH_EtchDisabledText:
        case SH_DitherDisabledText:
        case SH_ScrollView_FrameOnlyAroundContents:
        case SH_ItemView_ShowDecorationSelected:
        case SH_Table_GridLineColor:
            break;

        case SH_ComboBox_Popup:
            return 0;

        case SH_TabBar_Alignment:
            return Qt::AlignLeft;

        case SH_TabBar_ElideMode:
            return Qt::ElideNone;

        case SH_UnderlineShortcut:
            return 1;

        case SH_DialogButtonLayout:
            return QDialogButtonBox::GnomeLayout; // the main button is the last one, at the right

        case SH_DialogButtonBox_ButtonsHaveIcons:
        case SH_MessageBox_CenterButtons:
            return 0;

        case SH_LineEdit_PasswordCharacter:
            return 0x2022;

        case SH_FormLayoutLabelAlignment:
            return Qt::AlignLeft | Qt::AlignVCenter;

        default:
            break;
    }

    if (hint == SH_EtchDisabledText || hint == SH_DitherDisabledText) {
        return 0;
    }

    if (hint == SH_Table_GridLineColor) {
        return int(color(Theme::Line).rgba());
    }

    return QProxyStyle::styleHint(hint, option, w, data);
}


QSize AppStyle::sizeFromContents(ContentsType type, const QStyleOption *option, const QSize &size, const QWidget *w) const
{
    switch (type) {
        case CT_PushButton: {
            const QStyleOptionButton *b = qstyleoption_cast<const QStyleOptionButton *>(option);

            if (b == nullptr) {
                break;
            }

            const bool large = w != nullptr && w->property(largeKey).toBool();
            const int high = qMax(scaled(large ? 32 : 28), b->fontMetrics.height() + 8);

            if (b->text.isEmpty()) {
                return QSize(high, high);
            }

            int wide = b->fontMetrics.size(Qt::TextShowMnemonic, b->text).width() + 24;

            if (!b->icon.isNull()) {
                wide += scaled(16) + 6;
            }

            if (b->features & QStyleOptionButton::HasMenu) {
                wide += scaled(16);
            }

            return QSize(qMax(wide, high), high);
        }

        case CT_LineEdit:
            return QSize(size.width() + 24, qMax(scaled(32), option->fontMetrics.height() + 10));

        case CT_ComboBox:
            return QSize(size.width() + 24 + scaled(16) + 8, qMax(scaled(32), option->fontMetrics.height() + 10));

        case CT_CheckBox:
        case CT_RadioButton: {
            QSize s = QProxyStyle::sizeFromContents(type, option, size, w);

            if (isSwitch(w) && w->property("switchOnly").toBool()) {
                return QSize(scaled(32), scaled(20));
            }

            if (isSwitch(w)) {
                return QSize(size.width() + 16 + scaled(32), qMax(scaled(20), size.height()));
            }

            return QSize(s.width(), qMax(s.height(), scaled(20)));
        }

        case CT_MenuItem: {
            const QStyleOptionMenuItem *m = qstyleoption_cast<const QStyleOptionMenuItem *>(option);

            if (m != nullptr && m->menuItemType == QStyleOptionMenuItem::Separator) {
                return QSize(10, 9);
            }

            int wide = size.width() + 2 * 10 + scaled(16) + 8 + 12;

            if (m != nullptr && m->text.contains('\t')) {
                wide += 24;
            }

            return QSize(qMax(wide, 160), qMax(scaled(28), option->fontMetrics.height() + 8));
        }

        case CT_MenuBarItem:
            return QSize(size.width() + 16, qMax(scaled(28), option->fontMetrics.height() + 8));

        case CT_TabBarTab: {
            const QStyleOptionTab *t = qstyleoption_cast<const QStyleOptionTab *>(option);
            int wide = 0;

            if (t != nullptr) {
                wide = option->fontMetrics.size(Qt::TextShowMnemonic, t->text).width();
                const QTabBar *bar = qobject_cast<const QTabBar *>(w);
                const int number = bar != nullptr ? bar->tabData(t->tabIndex).toInt() : 0;
                const QString count = number > 0 ? QString::number(number) : QString();

                if (!count.isEmpty()) {
                    wide += 6 + option->fontMetrics.horizontalAdvance(count);
                }
            }

            // 8 px on the right separate the pills.
            return QSize(wide + 24 + 4, qMax(scaled(28), option->fontMetrics.height() + 8) + 16);
        }

        case CT_HeaderSection: {
            const QSize s = QProxyStyle::sizeFromContents(type, option, size, w);
            return QSize(s.width() + 16, qMax(scaled(32), option->fontMetrics.height() + 12));
        }

        case CT_ItemViewItem: {
            const QSize s = QProxyStyle::sizeFromContents(type, option, size, w);
            return QSize(s.width() + 8, qMax(scaled(28), s.height()));
        }

        default:
            break;
    }

    return QProxyStyle::sizeFromContents(type, option, size, w);
}


QRect AppStyle::subElementRect(SubElement element, const QStyleOption *option, const QWidget *w) const
{
    switch (element) {
        case SE_LineEditContents:
            // Inside a combo box the field already has the room.
            return qobject_cast<const QComboBox *>(w != nullptr ? w->parentWidget() : nullptr) != nullptr
                   ? option->rect : option->rect.adjusted(10, 1, -10, -1);

        case SE_CheckBoxClickRect:
        case SE_RadioButtonClickRect:
            return option->rect;

        case SE_CheckBoxFocusRect:
        case SE_RadioButtonFocusRect:
            return option->rect;

        case SE_CheckBoxIndicator:
            if (isSwitch(w)) {
                const QSize s(scaled(32), scaled(20));
                return visualRect(option->direction, option->rect,
                                  QRect(option->rect.right() + 1 - s.width(), option->rect.center().y() - s.height() / 2 + 1, s.width(), s.height()));
            }

            break;

        case SE_CheckBoxContents:
            if (isSwitch(w)) {
                return visualRect(option->direction, option->rect, option->rect.adjusted(0, 0, -scaled(32) - 16, 0));
            }

            break;

        case SE_PushButtonFocusRect:
        case SE_PushButtonContents:
            return option->rect.adjusted(12, 0, -12, 0);

        case SE_ProgressBarGroove:
        case SE_ProgressBarContents:
        case SE_ProgressBarLabel:
            return option->rect;

        case SE_TabWidgetTabContents:
        case SE_TabWidgetTabPane: {
            const QStyleOptionTabWidgetFrame *f = qstyleoption_cast<const QStyleOptionTabWidgetFrame *>(option);
            return f != nullptr ? f->rect.adjusted(0, f->tabBarSize.height(), 0, 0) : option->rect;
        }

        case SE_TabWidgetTabBar: {
            const QStyleOptionTabWidgetFrame *f = qstyleoption_cast<const QStyleOptionTabWidgetFrame *>(option);

            if (f != nullptr) {
                return QRect(f->rect.left() + 16, f->rect.top(), qMin(f->rect.width() - 32, f->tabBarSize.width()), f->tabBarSize.height());
            }

            break;
        }

        default:
            break;
    }

    return QProxyStyle::subElementRect(element, option, w);
}


QRect AppStyle::subControlRect(ComplexControl control, const QStyleOptionComplex *option, SubControl sub, const QWidget *w) const
{
    if (control == CC_ComboBox) {
        const QRect r = option->rect;
        const int arrow = scaled(16) + 16;

        switch (sub) {
            case SC_ComboBoxArrow:
                return visualRect(option->direction, r, QRect(r.right() + 1 - arrow, r.top(), arrow, r.height()));

            case SC_ComboBoxEditField:
                return visualRect(option->direction, r, r.adjusted(10, 1, -arrow, -1));

            case SC_ComboBoxListBoxPopup:
                return r.adjusted(0, 4, 0, 4);

            default:
                return r;
        }
    }

    if (control == CC_ScrollBar) {
        const QStyleOptionSlider *s = qstyleoption_cast<const QStyleOptionSlider *>(option);

        if (s == nullptr) {
            return QRect();
        }

        // No arrow buttons, so the groove takes the whole bar.
        const bool horizontal = s->orientation == Qt::Horizontal;
        const int length = horizontal ? s->rect.width() : s->rect.height();
        const qint64 range = qint64(s->maximum) - s->minimum;
        int slider = length;

        if (range > 0) {
            slider = qMin(length, qMax(32, int(qint64(length) * s->pageStep / (range + s->pageStep))));
        }

        const int at = sliderPositionFromValue(s->minimum, s->maximum, s->sliderPosition, length - slider, s->upsideDown);
        QRect part;

        switch (sub) {
            case SC_ScrollBarGroove:
                return s->rect;

            case SC_ScrollBarSlider:
                part = horizontal ? QRect(at, 0, slider, s->rect.height()) : QRect(0, at, s->rect.width(), slider);
                break;

            case SC_ScrollBarSubPage:
                part = horizontal ? QRect(0, 0, at, s->rect.height()) : QRect(0, 0, s->rect.width(), at);
                break;

            case SC_ScrollBarAddPage:
                part = horizontal ? QRect(at + slider, 0, length - at - slider, s->rect.height())
                       : QRect(0, at + slider, s->rect.width(), length - at - slider);
                break;

            default:
                return QRect();
        }

        return visualRect(s->direction, s->rect, part.translated(s->rect.topLeft()));
    }

    return QProxyStyle::subControlRect(control, option, sub, w);
}


void AppStyle::drawPrimitive(PrimitiveElement element, const QStyleOption *option, QPainter *p, const QWidget *w) const
{
    const bool enabled = option->state & State_Enabled;

    switch (element) {
        case PE_FrameFocusRect: // each control draws its own ring
        case PE_FrameTabWidget:
        case PE_FrameTabBarBase:
        case PE_FrameStatusBarItem:
        case PE_PanelMenuBar:
        case PE_FrameButtonTool:
        case PE_PanelStatusBar:
        case PE_PanelItemViewRow:
        case PE_FrameDefaultButton:
            return;

        case PE_PanelLineEdit:
        case PE_FrameLineEdit: {
            // A combo box draws the box around its own field.
            if (w != nullptr && qobject_cast<const QComboBox *>(w->parentWidget()) != nullptr) {
                return;
            }

            const QStyleOptionFrame *f = qstyleoption_cast<const QStyleOptionFrame *>(option);

            if (f != nullptr && f->lineWidth <= 0 && element == PE_PanelLineEdit && w != nullptr
                    && qobject_cast<const QLineEdit *>(w) != nullptr && !static_cast<const QLineEdit *>(w)->hasFrame()) {
                return;
            }

            const bool error = w != nullptr && w->property(errorKey).toBool();
            const bool focus = option->state & State_HasFocus;
            paintBox(p, option->rect, 6, color(enabled ? Theme::Raised : Theme::Subtle),
                     color(error ? Theme::DangerLine : focus ? Theme::Focus : enabled ? Theme::InputLine : Theme::Line),
                     focus ? 1.5 : Theme::border);
            return;
        }

        case PE_Frame:
            if (isInput(w) && static_cast<const QFrame *>(w)->frameShape() != QFrame::NoFrame) {
                const bool error = w->property(errorKey).toBool();
                const bool focus = w->hasFocus();
                paintBox(p, option->rect, 6, color(enabled ? Theme::Raised : Theme::Subtle),
                         color(error ? Theme::DangerLine : focus ? Theme::Focus : enabled ? Theme::InputLine : Theme::Line),
                         focus ? 1.5 : Theme::border);
            }

            return;

        case PE_IndicatorCheckBox:
        case PE_IndicatorItemViewItemCheck:
            drawCheck(option, p, w, false);
            return;

        case PE_IndicatorRadioButton:
            drawCheck(option, p, w, true);
            return;

        case PE_FrameGroupBox:
            paintBox(p, option->rect, 10, Qt::transparent, color(Theme::Line), Theme::border);
            return;

        case PE_PanelMenu:
        case PE_FrameMenu:
            if (element == PE_PanelMenu) {
                paintBox(p, option->rect, 8, color(Theme::Raised), color(Theme::isDark() ? Theme::ControlOff : Theme::InputLine), Theme::border);
            }

            return;

        case PE_PanelTipLabel:
            p->fillRect(option->rect, color(Theme::Raised));
            paintBox(p, option->rect, 0, color(Theme::Raised), color(Theme::InputLine), Theme::border);
            return;

        case PE_PanelItemViewItem: {
            const QStyleOptionViewItem *v = qstyleoption_cast<const QStyleOptionViewItem *>(option);

            if (v != nullptr && v->backgroundBrush.style() != Qt::NoBrush) {
                p->fillRect(option->rect, v->backgroundBrush);
            }

            if (option->state & State_Selected) {
                p->fillRect(option->rect, color(Theme::AccentWash));
            } else if ((option->state & State_MouseOver) && enabled) {
                p->fillRect(option->rect, color(Theme::Hover));
            }

            return;
        }

        case PE_PanelButtonTool: {
            const bool on = option->state & (State_Sunken | State_On);

            if (on || (option->state & State_MouseOver && enabled)) {
                paintBox(p, option->rect, 8, color(on ? Theme::Active : Theme::Hover), Qt::transparent, 0);
            }

            return;
        }

        case PE_IndicatorArrowDown:
            Icons::paint(p, "chevron-down", option->rect, color(enabled ? Theme::TextSecondary : Theme::ControlOff));
            return;

        case PE_IndicatorArrowRight:
            Icons::paint(p, "chevron-right", option->rect, color(enabled ? Theme::TextSecondary : Theme::ControlOff));
            return;

        default:
            QProxyStyle::drawPrimitive(element, option, p, w);
    }
}


void AppStyle::drawCheck(const QStyleOption *option, QPainter *p, const QWidget *w, bool radio) const
{
    const bool enabled = option->state & State_Enabled;
    const bool on = option->state & State_On;
    const QRectF r = QRectF(option->rect);

    if (isSwitch(w)) {
        const qreal t = fade(w, "switchFade", on);
        const QColor track = enabled ? mix(color(Theme::ControlOff), color(Theme::Accent), t) : color(Theme::Line);
        paintBox(p, r, r.height() / 2, track, Qt::transparent, 0);
        const qreal gap = r.height() / 10;
        const qreal side = r.height() - 2 * gap;
        const qreal travel = r.width() - side - 2 * gap;
        const qreal at = option->direction == Qt::RightToLeft ? 1 - t : t;
        paintBox(p, QRectF(r.left() + gap + travel * at, r.top() + gap, side, side), side / 2,
                 enabled ? QColor(Qt::white) : color(Theme::Raised), Qt::transparent, 0);
        return;
    }

    const QRectF box = r.adjusted(0.75, 0.75, -0.75, -0.75);
    const qreal radius = radio ? box.height() / 2 : 4;

    if (radio) {
        paintBox(p, box, radius, color(Theme::Raised), color(!enabled ? Theme::Line : on ? Theme::Accent : Theme::InputLine), on ? 1.5 : 1.5);

        if (on) {
            const qreal inset = box.width() * 0.28;
            paintBox(p, box.adjusted(inset, inset, -inset, -inset), box.width(), color(enabled ? Theme::Accent : Theme::ControlOff), Qt::transparent, 0);
        }

        return;
    }

    const bool filled = on || (option->state & State_NoChange);

    if (filled) {
        paintBox(p, box, radius, color(enabled ? Theme::Accent : Theme::ControlOff), Qt::transparent, 0);
        p->save();
        p->setRenderHint(QPainter::Antialiasing);
        p->setPen(QPen(color(Theme::OnAccent), 1.6, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        QPainterPath mark;

        if (option->state & State_NoChange) {
            mark.moveTo(box.left() + box.width() * 0.28, box.center().y());
            mark.lineTo(box.left() + box.width() * 0.72, box.center().y());
        } else {
            mark.moveTo(box.left() + box.width() * 0.27, box.top() + box.height() * 0.53);
            mark.lineTo(box.left() + box.width() * 0.43, box.top() + box.height() * 0.69);
            mark.lineTo(box.left() + box.width() * 0.74, box.top() + box.height() * 0.33);
        }

        p->drawPath(mark);
        p->restore();
        return;
    }

    paintBox(p, box, radius, color(Theme::Raised), color(enabled ? Theme::InputLine : Theme::Line), 1.5);
}


void AppStyle::drawButton(const QStyleOption *option, QPainter *p, const QWidget *w) const
{
    const ButtonKind kind = kindOf(w);
    const bool enabled = option->state & State_Enabled;
    const bool down = option->state & (State_Sunken | State_On);
    const qreal t = fade(w, "hoverFade", enabled && (option->state & State_MouseOver));
    const qreal radius = kind == ButtonKind::IconOnly ? 8 : option->rect.height() / 2.0;
    QColor fill, line = Qt::transparent;

    switch (kind) {
        case ButtonKind::Primary:
            fill = !enabled ? color(Theme::Active) : down ? color(Theme::AccentPressed) : mix(color(Theme::Accent), color(Theme::AccentHover), t);
            break;

        case ButtonKind::Danger:
            fill = !enabled ? color(Theme::Active) : mix(color(Theme::DangerButton), color(Theme::DangerButtonHover), down ? 1 : t);
            break;

        case ButtonKind::Ghost:
        case ButtonKind::IconOnly:
            fill = down ? color(Theme::Active) : mix(clear(Theme::Hover), color(Theme::Hover), t);
            break;

        case ButtonKind::Outline:
            fill = down ? color(Theme::Active) : mix(color(Theme::Raised), color(Theme::Hover), t);
            line = color(Theme::Line);
            break;
    }

    paintBox(p, option->rect, radius, fill, line, Theme::border);

    if (keyboardFocus(option)) {
        paintFocusRing(p, option->rect, radius);
    }
}


void AppStyle::drawButtonLabel(const QStyleOption *option, QPainter *p, const QWidget *w) const
{
    const QStyleOptionButton *b = qstyleoption_cast<const QStyleOptionButton *>(option);

    if (b == nullptr) {
        return;
    }

    const ButtonKind kind = kindOf(w);
    const bool enabled = option->state & State_Enabled;
    const bool strong = kind == ButtonKind::Primary || kind == ButtonKind::Danger;
    const QColor ink = !enabled ? color(strong ? Theme::TextTertiary : Theme::ControlOff)
                       : color(strong ? Theme::OnAccent : kind == ButtonKind::Ghost ? Theme::TextSecondary : Theme::Text);
    const int side = scaled(16);
    QRect r = option->rect;
    const int text = b->text.isEmpty() ? 0 : option->fontMetrics.size(Qt::TextShowMnemonic, b->text).width();
    const int menu = b->features & QStyleOptionButton::HasMenu ? side : 0;
    int total = text + menu;

    if (!b->icon.isNull()) {
        total += side + (text > 0 ? 6 : 0);
    }

    int x = r.left() + qMax(0, (r.width() - total) / 2);

    if (!b->icon.isNull()) {
        const QRect at(x, r.center().y() - side / 2 + 1, side, side);
        b->icon.paint(p, visualRect(option->direction, r, at), Qt::AlignCenter, enabled ? QIcon::Normal : QIcon::Disabled);
        x += side + 6;
    }

    if (text > 0) {
        p->save();
        p->setPen(ink);
        int flags = Qt::AlignVCenter | Qt::AlignLeft | Qt::TextShowMnemonic;

        if (!proxy()->styleHint(SH_UnderlineShortcut, option, w, nullptr)) {
            flags |= Qt::TextHideMnemonic;
        }

        const int room = qMin(text, r.right() - x + 1 - menu);
        p->drawText(visualRect(option->direction, r, QRect(x, r.top(), qMax(0, room + 1), r.height())), flags, b->text);
        p->restore();
        x += text;
    }

    if (menu > 0) {
        Icons::paint(p, "chevron-down", visualRect(option->direction, r, QRect(x + 2, r.center().y() - 6, 14, 14)), ink);
    }
}


void AppStyle::drawMenuItem(const QStyleOption *option, QPainter *p, const QWidget *w) const
{
    const QStyleOptionMenuItem *m = qstyleoption_cast<const QStyleOptionMenuItem *>(option);

    if (m == nullptr) {
        return;
    }

    if (m->menuItemType == QStyleOptionMenuItem::Separator) {
        const qreal y = option->rect.center().y() + 0.5;
        p->save();
        p->setRenderHint(QPainter::Antialiasing);
        p->setPen(QPen(color(Theme::Line), Theme::border));
        p->drawLine(QPointF(option->rect.left() - 4, y), QPointF(option->rect.right() + 4, y));
        p->restore();
        return;
    }

    const bool enabled = option->state & State_Enabled;

    if ((option->state & State_Selected) && enabled) {
        paintBox(p, option->rect, 6, color(Theme::Hover), Qt::transparent, 0);
    }

    const bool danger = w != nullptr && w->property("dangerText").toString() == m->text;
    const QColor ink = color(!enabled ? Theme::ControlOff : danger ? Theme::Danger : Theme::Text);
    const int side = scaled(16);
    const QRect r = option->rect;
    const QRect slot(r.left() + 10, r.center().y() - side / 2 + 1, side, side);

    if (m->checkType != QStyleOptionMenuItem::NotCheckable) {
        if (m->checked) {
            QStyleOption tick(*option);
            tick.rect = visualRect(option->direction, r, slot);
            tick.state = State_Enabled | State_On;
            Icons::paint(p, "check", tick.rect, color(enabled ? Theme::TextAccent : Theme::ControlOff));
        }
    } else if (!m->icon.isNull()) {
        m->icon.paint(p, visualRect(option->direction, r, slot), Qt::AlignCenter, enabled ? QIcon::Normal : QIcon::Disabled);
    }

    // The list of a combo box has no icon column.
    const bool list = qobject_cast<const QComboBox *>(w) != nullptr;
    const int left = list && m->icon.isNull() && !m->checked ? 10 : 10 + side + 8;
    QString label = m->text;
    QString keys;
    const int tab = label.indexOf('\t');

    if (tab >= 0) {
        keys = label.mid(tab + 1);
        label.truncate(tab);
    }

    p->save();
    p->setFont(m->font);
    p->setPen(ink);
    p->drawText(visualRect(option->direction, r, r.adjusted(left, 0, -10, 0)), Qt::AlignVCenter | Qt::AlignLeft | Qt::TextShowMnemonic | Qt::TextSingleLine, label);

    if (!keys.isEmpty()) {
        p->setPen(color(enabled ? Theme::TextTertiary : Theme::ControlOff));
        p->drawText(visualRect(option->direction, r, r.adjusted(left, 0, -10, 0)), Qt::AlignVCenter | Qt::AlignRight, keys);
    }

    p->restore();

    if (m->menuItemType == QStyleOptionMenuItem::SubMenu) {
        Icons::paint(p, option->direction == Qt::RightToLeft ? "chevron-left" : "chevron-right",
                     visualRect(option->direction, r, QRect(r.right() - 10 - 13, r.center().y() - 6, 14, 14)), color(enabled ? Theme::TextSecondary : Theme::ControlOff));
    }
}


void AppStyle::drawTab(const QStyleOption *option, QPainter *p, const QWidget *w) const
{
    const QStyleOptionTab *t = qstyleoption_cast<const QStyleOptionTab *>(option);

    if (t == nullptr) {
        return;
    }

    const bool selected = option->state & State_Selected;
    const bool enabled = option->state & State_Enabled;
    const QRect pill = option->rect.adjusted(0, 8, -4, -8);

    if (selected || (enabled && (option->state & State_MouseOver))) {
        paintBox(p, pill, pill.height() / 2.0, color(selected ? Theme::Active : Theme::Hover), Qt::transparent, 0);
    }

    if (keyboardFocus(option) && selected) {
        paintFocusRing(p, pill, pill.height() / 2.0);
    }

    const QTabBar *bar = qobject_cast<const QTabBar *>(w);
    const int number = bar != nullptr ? bar->tabData(t->tabIndex).toInt() : 0;
    const QString count = number > 0 ? QString::number(number) : QString();
    p->save();
    p->setPen(color(!enabled ? Theme::ControlOff : selected ? Theme::Text : Theme::TextSecondary));
    const QRect text = pill.adjusted(12, 0, -12, 0);
    p->drawText(text, Qt::AlignVCenter | Qt::AlignLeft | Qt::TextShowMnemonic, t->text);

    if (!count.isEmpty()) {
        p->setFont(Theme::font(Theme::SmallStrong));
        p->setPen(color(Theme::Danger));
        p->drawText(text, Qt::AlignVCenter | Qt::AlignRight, count);
    }

    p->restore();
}


void AppStyle::drawProgress(const QStyleOption *option, QPainter *p, const QWidget *w) const
{
    const QStyleOptionProgressBar *b = qstyleoption_cast<const QStyleOptionProgressBar *>(option);

    if (b == nullptr) {
        return;
    }

    const qreal high = 4;
    const QRect room = w != nullptr ? option->rect.marginsRemoved(w->contentsMargins()) : option->rect;
    const QRectF track(room.left(), room.center().y() + 0.5 - high / 2, room.width(), high);
    paintBox(p, track, 2, color(Theme::Active), Qt::transparent, 0);
    p->save();
    QPainterPath round;
    round.addRoundedRect(track, 2, 2);
    p->setRenderHint(QPainter::Antialiasing);
    p->setClipPath(round);

    if (b->maximum <= b->minimum) {
        // The size is unknown: a short bar crosses the track, or stands still without animations.
        const qreal part = track.width() * 0.3;
        qreal at = 0.35;

        if (!Theme::reducedMotion() && w != nullptr) {
            at = (QDateTime::currentMSecsSinceEpoch() % 1400) / 1400.0;
            QTimer::singleShot(33, const_cast<QWidget *>(w), qOverload<>(&QWidget::update));
        }

        p->fillRect(QRectF(track.left() - part + (track.width() + part) * at, track.top(), part, high), color(Theme::Accent));
    } else {
        const qreal done = qreal(b->progress - b->minimum) / (qint64(b->maximum) - b->minimum);
        paintBox(p, QRectF(track.left(), track.top(), track.width() * qBound(0.0, done, 1.0), high), 2, color(Theme::Accent), Qt::transparent, 0);
    }

    p->restore();
}


void AppStyle::drawControl(ControlElement element, const QStyleOption *option, QPainter *p, const QWidget *w) const
{
    switch (element) {
        case CE_PushButton:
            drawButton(option, p, w);
            drawButtonLabel(option, p, w);
            return;

        case CE_PushButtonBevel:
            drawButton(option, p, w);
            return;

        case CE_PushButtonLabel:
            drawButtonLabel(option, p, w);
            return;

        case CE_CheckBoxLabel:
            if (w == nullptr || !w->property("switchOnly").toBool()) { // else the row beside it shows the text
                QProxyStyle::drawControl(element, option, p, w);
            }

            return;

        case CE_CheckBox:
        case CE_RadioButton:
            if (isSwitch(w)) { // the base style asks itself, not this one, where the parts go
                const QStyleOptionButton *b = qstyleoption_cast<const QStyleOptionButton *>(option);

                if (b != nullptr) {
                    QStyleOptionButton part = *b;
                    part.rect = subElementRect(SE_CheckBoxIndicator, b, w);
                    drawCheck(&part, p, w, false);
                    part.rect = subElementRect(SE_CheckBoxContents, b, w);
                    drawControl(CE_CheckBoxLabel, &part, p, w);
                }
            } else {
                QProxyStyle::drawControl(element, option, p, w);
            }

            if (keyboardFocus(option)) {
                paintFocusRing(p, QRectF(option->rect), 6);
            }

            return;

        case CE_MenuItem:
            drawMenuItem(option, p, w);
            return;

        case CE_MenuEmptyArea:
        case CE_MenuHMargin:
        case CE_MenuVMargin:
        case CE_MenuTearoff:
        case CE_SizeGrip:
        case CE_DockWidgetTitle:
            return;

        case CE_MenuBarEmptyArea:
            p->fillRect(option->rect, color(Theme::Canvas));
            return;

        case CE_MenuBarItem: {
            const QStyleOptionMenuItem *m = qstyleoption_cast<const QStyleOptionMenuItem *>(option);
            p->fillRect(option->rect, color(Theme::Canvas));

            if (m == nullptr) {
                return;
            }

            const bool enabled = option->state & State_Enabled;

            if (enabled && (option->state & (State_Selected | State_Sunken))) {
                paintBox(p, option->rect.adjusted(0, 2, 0, -2), 6, color(Theme::Active), Qt::transparent, 0);
            }

            p->save();
            p->setPen(color(enabled ? Theme::TextSecondary : Theme::ControlOff));
            int flags = Qt::AlignCenter | Qt::TextShowMnemonic | Qt::TextSingleLine;

            if (!proxy()->styleHint(SH_UnderlineShortcut, option, w, nullptr)) {
                flags |= Qt::TextHideMnemonic;
            }

            p->drawText(option->rect, flags, m->text);
            p->restore();
            return;
        }

        case CE_TabBarTab:
        case CE_TabBarTabShape:
            drawTab(option, p, w);
            return;

        case CE_TabBarTabLabel:
            return;

        case CE_ProgressBar:
            drawProgress(option, p, w);
            return;

        case CE_ProgressBarGroove:
        case CE_ProgressBarContents:
        case CE_ProgressBarLabel:
            return;

        case CE_HeaderEmptyArea:
        case CE_HeaderSection: {
            p->fillRect(option->rect, color(Theme::Surface));
            p->save();
            p->setRenderHint(QPainter::Antialiasing);
            p->setPen(QPen(color(Theme::Line), Theme::border));
            const qreal y = option->rect.bottom() + 1 - Theme::border / 2;
            p->drawLine(QPointF(option->rect.left(), y), QPointF(option->rect.right() + 1, y));
            p->restore();
            return;
        }

        case CE_HeaderLabel: {
            const QStyleOptionHeader *h = qstyleoption_cast<const QStyleOptionHeader *>(option);

            if (h == nullptr) {
                return;
            }

            p->save();
            p->setPen(color(Theme::TextTertiary));
            const QRect r = option->rect.adjusted(4, 0, -4, 0);
            p->drawText(r, Qt::AlignVCenter | Qt::AlignLeft, h->fontMetrics.elidedText(h->text, Qt::ElideRight, r.width()));
            p->restore();
            return;
        }

        case CE_Header: {
            const QStyleOptionHeader *h = qstyleoption_cast<const QStyleOptionHeader *>(option);

            if (h == nullptr) {
                return;
            }

            drawControl(CE_HeaderSection, option, p, w);
            QStyleOptionHeader label(*h);
            label.rect = option->rect.adjusted(12, 0, -4, 0);
            drawControl(CE_HeaderLabel, &label, p, w);
            return;
        }

        case CE_ComboBoxLabel: {
            const QStyleOptionComboBox *c = qstyleoption_cast<const QStyleOptionComboBox *>(option);

            if (c == nullptr || c->editable) {
                return;
            }

            p->save();
            p->setPen(color(option->state & State_Enabled ? Theme::Text : Theme::ControlOff));
            const QRect r = subControlRect(CC_ComboBox, c, SC_ComboBoxEditField, w);
            p->drawText(r.adjusted(2, 0, 0, 0), Qt::AlignVCenter | Qt::AlignLeft | Qt::TextSingleLine, option->fontMetrics.elidedText(c->currentText, Qt::ElideRight, r.width() - 2));
            p->restore();
            return;
        }

        case CE_Splitter:
            return;

        case CE_ShapedFrame: {
            const QStyleOptionFrame *f = qstyleoption_cast<const QStyleOptionFrame *>(option);

            if (f != nullptr && (f->frameShape == QFrame::HLine || f->frameShape == QFrame::VLine)) {
                p->save();
                p->setRenderHint(QPainter::Antialiasing);
                p->setPen(QPen(color(Theme::Line), Theme::border));
                const QRectF r(option->rect);

                if (f->frameShape == QFrame::HLine) {
                    p->drawLine(QPointF(r.left(), r.center().y()), QPointF(r.right(), r.center().y()));
                } else {
                    p->drawLine(QPointF(r.center().x(), r.top()), QPointF(r.center().x(), r.bottom()));
                }

                p->restore();
                return;
            }

            drawPrimitive(PE_Frame, option, p, w);
            return;
        }

        default:
            QProxyStyle::drawControl(element, option, p, w);
    }
}


void AppStyle::drawComplexControl(ComplexControl control, const QStyleOptionComplex *option, QPainter *p, const QWidget *w) const
{
    if (control == CC_ComboBox) {
        const QStyleOptionComboBox *c = qstyleoption_cast<const QStyleOptionComboBox *>(option);
        const bool enabled = option->state & State_Enabled;
        const bool error = w != nullptr && w->property(errorKey).toBool();
        // A list box shows its ring for the keyboard only, a field whenever the user types in it.
        const bool focus = c != nullptr && c->editable ? bool(option->state & State_HasFocus) : keyboardFocus(option);
        const qreal t = fade(w, "hoverFade", enabled && (option->state & State_MouseOver) && c != nullptr && !c->editable);
        paintBox(p, option->rect, 6, enabled ? mix(color(Theme::Raised), color(Theme::Hover), t) : color(Theme::Subtle),
                 color(error ? Theme::DangerLine : focus ? Theme::Focus : enabled ? Theme::InputLine : Theme::Line), focus ? 1.5 : Theme::border);
        const QRect arrow = subControlRect(CC_ComboBox, option, SC_ComboBoxArrow, w);
        const int side = scaled(16);
        Icons::paint(p, "chevron-down", QRect(arrow.center().x() - side / 2, arrow.center().y() - side / 2 + 1, side, side),
                     color(enabled ? Theme::TextSecondary : Theme::ControlOff));
        return;
    }

    if (control == CC_ScrollBar) {
        const QStyleOptionSlider *s = qstyleoption_cast<const QStyleOptionSlider *>(option);

        if (s == nullptr || s->maximum <= s->minimum) {
            return;
        }

        const bool active = option->state & (State_MouseOver | State_Sunken);
        QRectF bar = subControlRect(CC_ScrollBar, option, SC_ScrollBarSlider, w);
        const qreal thin = active ? 3 : 4;

        if (s->orientation == Qt::Horizontal) {
            bar.adjust(2, thin, -2, -thin);
        } else {
            bar.adjust(thin, 2, -thin, -2);
        }

        paintBox(p, bar, 3, color(active ? Theme::TextTertiary : Theme::ControlOff), Qt::transparent, 0);
        return;
    }

    QProxyStyle::drawComplexControl(control, option, p, w);
}
