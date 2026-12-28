// SPDX-License-Identifier: GPL-3.0-or-later

// The app's icons, drawn from paths so that they stay sharp and take any colour.

#ifndef ICONS_H
#define ICONS_H

#include <QIcon>
#include <QPainterPath>
#include <QString>
#include "theme.h"

class QPainter;

namespace Icons
{
/// Is the icon @p name part of this build?
bool has(const QString &name);

/// Paints icon @p name into @p box.
void paint(QPainter *p, const QString &name, const QRectF &box, const QColor &color);

/// An icon in the colour @p tone, which follows light and dark. It is empty when this build lacks @p name.
QIcon icon(const QString &name, Theme::Color tone = Theme::TextSecondary);
}

#endif
