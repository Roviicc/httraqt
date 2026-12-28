// SPDX-License-Identifier: GPL-3.0-or-later

// Draws every standard control as the design has it, on top of Qt's Fusion style.

#ifndef APPSTYLE_H
#define APPSTYLE_H

#include <QProxyStyle>

class QAbstractButton;

/// How a QPushButton looks. Outline is the default.
enum class ButtonKind { Outline, Primary, Ghost, Danger, IconOnly };

void setButtonKind(QAbstractButton *button, ButtonKind kind);
/// Makes @p button 32 px high rather than 28, for a dialog's footer.
void setButtonLarge(QAbstractButton *button);
/// Shows a check box as a settings row: its text on the left, a switch at the right edge.
void setSwitch(QAbstractButton *box);
/// Draws the border of @p field in the danger colour.
void setFieldError(QWidget *field, bool error);

class AppStyle : public QProxyStyle
{
        Q_OBJECT

    public:
        AppStyle();

        void polish(QWidget *w) override;
        void polish(QPalette &p) override;
        void polish(QApplication *app) override;
        void unpolish(QWidget *w) override;
        void unpolish(QApplication *app) override;
        QIcon standardIcon(StandardPixmap id, const QStyleOption *option, const QWidget *w) const override;
        int pixelMetric(PixelMetric metric, const QStyleOption *option, const QWidget *w) const override;
        int styleHint(StyleHint hint, const QStyleOption *option, const QWidget *w, QStyleHintReturn *data) const override;
        QSize sizeFromContents(ContentsType type, const QStyleOption *option, const QSize &size, const QWidget *w) const override;
        QRect subElementRect(SubElement element, const QStyleOption *option, const QWidget *w) const override;
        QRect subControlRect(ComplexControl control, const QStyleOptionComplex *option, SubControl sub, const QWidget *w) const override;
        void drawPrimitive(PrimitiveElement element, const QStyleOption *option, QPainter *p, const QWidget *w) const override;
        void drawControl(ControlElement element, const QStyleOption *option, QPainter *p, const QWidget *w) const override;
        void drawComplexControl(ComplexControl control, const QStyleOptionComplex *option, QPainter *p, const QWidget *w) const override;

    private:
        /// How far @p w has faded towards @p on, from 0 to 1. A change starts a short fade.
        qreal fade(const QWidget *w, const char *what, bool on) const;
        void drawButton(const QStyleOption *option, QPainter *p, const QWidget *w) const;
        void drawButtonLabel(const QStyleOption *option, QPainter *p, const QWidget *w) const;
        void drawCheck(const QStyleOption *option, QPainter *p, const QWidget *w, bool radio) const;
        void drawMenuItem(const QStyleOption *option, QPainter *p, const QWidget *w) const;
        void drawTab(const QStyleOption *option, QPainter *p, const QWidget *w) const;
        void drawProgress(const QStyleOption *option, QPainter *p, const QWidget *w) const;
};

/// Paints a rounded box whose hairline border lies inside @p rect.
void paintBox(QPainter *p, const QRectF &rect, qreal radius, const QColor &fill, const QColor &line, qreal width);
/// Paints the 2 px focus ring around @p rect.
void paintFocusRing(QPainter *p, const QRectF &rect, qreal radius);

#endif
