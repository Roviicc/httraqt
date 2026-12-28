// SPDX-License-Identifier: GPL-3.0-or-later

#include "includes/icons.h"

#include <QHash>
#include <QIconEngine>
#include <QPainter>
#include <QPixmap>
#include <cstdlib>

namespace
{
// One outline on the 16 x 16 grid, in SVG path commands M, L, C and Z.
struct Shape {
    const char *name;
    double dx;
    double dy;
    bool evenOdd;
    const char *path;
};

// The drawings have their own licence, so they stay out of this file.
const Shape shapes[] = {
#ifdef HTTRAQT_ICON_DATA
#include HTTRAQT_ICON_DATA
#endif
    {nullptr, 0, 0, false, nullptr}
};

QPainterPath parse(const Shape &s)
{
    QPainterPath path;
    path.setFillRule(s.evenOdd ? Qt::OddEvenFill : Qt::WindingFill);
    const char *at = s.path;
    char command = 0;

    const auto number = [&at]() {
        while (*at == ' ' || *at == ',') {
            at++;
        }

        char *end = nullptr;
        const double v = std::strtod(at, &end);
        at = end != nullptr && end != at ? end : at + 1;
        return v;
    };
    const auto point = [&]() {
        const double x = number();
        const double y = number();
        return QPointF(x + s.dx, y + s.dy);
    };

    while (*at != 0) {
        if (*at == ' ' || *at == ',') {
            at++;
            continue;
        }

        if (*at == 'M' || *at == 'L' || *at == 'C' || *at == 'Z') {
            command = *at++;
        }

        if (command == 'M') {
            path.moveTo(point());
            command = 'L'; // further pairs are lines
        } else if (command == 'L') {
            path.lineTo(point());
        } else if (command == 'C') {
            const QPointF a = point();
            const QPointF b = point();
            path.cubicTo(a, b, point());
        } else if (command == 'Z') {
            path.closeSubpath();
            command = 0;
        } else {
            break;
        }
    }

    return path;
}

const QHash<QString, QList<QPainterPath> > &library()
{
    static const QHash<QString, QList<QPainterPath> > all = [] {
        QHash<QString, QList<QPainterPath> > h;

        for (const Shape *s = shapes; s->name != nullptr; s++)
        {
            h[QString::fromLatin1(s->name)] << parse(*s);
        }

        return h;
    }();
    return all;
}

class Engine : public QIconEngine
{
    public:
        Engine(const QString &iconName, Theme::Color iconTone) : name(iconName), tone(iconTone) {}

        void paint(QPainter *p, const QRect &rect, QIcon::Mode mode, QIcon::State) override
        {
            Icons::paint(p, name, rect, Theme::color(mode == QIcon::Disabled ? Theme::ControlOff : tone));
        }

        QPixmap pixmap(const QSize &size, QIcon::Mode mode, QIcon::State state) override
        {
            QPixmap pix(size);
            pix.fill(Qt::transparent);
            QPainter p(&pix);
            paint(&p, QRect(QPoint(0, 0), size), mode, state);
            return pix;
        }

        QIconEngine *clone() const override
        {
            return new Engine(name, tone);
        }

    private:
        QString name;
        Theme::Color tone;
};
}


bool Icons::has(const QString &name)
{
    return library().contains(name);
}


void Icons::paint(QPainter *p, const QString &name, const QRectF &box, const QColor &color)
{
    const QList<QPainterPath> paths = library().value(name);

    if (paths.isEmpty()) {
        return;
    }

    const qreal side = qMin(box.width(), box.height());
    p->save();
    p->setRenderHint(QPainter::Antialiasing);
    p->translate(box.center().x() - side / 2, box.center().y() - side / 2);
    p->scale(side / 16, side / 16);

    for (const QPainterPath &path : paths) {
        p->fillPath(path, color);
    }

    p->restore();
}


QIcon Icons::icon(const QString &name, Theme::Color tone)
{
    return has(name) ? QIcon(new Engine(name, tone)) : QIcon();
}
