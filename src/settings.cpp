#include "settings.h"

#include <QSettings>

namespace {
const QString kIconColorKey = QStringLiteral("Tray/IconColor");
const QString kWindowGroup = QStringLiteral("RecentEventWindow");
const QString kSizeKey = QStringLiteral("Size");
const QString kPositionKey = QStringLiteral("Position");
}  // namespace

AppSettings AppSettings::load()
{
    AppSettings s;
    QSettings settings;
    s.iconColor = settings.value(kIconColorKey, s.iconColor).value<QColor>();
    settings.beginGroup(kWindowGroup);
    s.windowSize = settings.value(kSizeKey, s.windowSize).toSize();
    s.windowPos = settings.value(kPositionKey, QPoint(0, 0)).toPoint();
    settings.endGroup();
    return s;
}

void AppSettings::save() const
{
    QSettings settings;
    settings.setValue(kIconColorKey, iconColor);
    settings.beginGroup(kWindowGroup);
    settings.setValue(kSizeKey, windowSize);
    settings.setValue(kPositionKey, windowPos);
    settings.endGroup();
}
