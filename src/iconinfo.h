#pragma once

#include <QColor>
#include <QCoreApplication>
#include <QPixmap>
#include <QString>
#include <QStringList>
#include <QVector>

// Static helpers describing the tray icons and the predefined icon colors.
class IconInfo
{
    Q_DECLARE_TR_FUNCTIONS(IconInfo)

public:
    IconInfo() = delete;

    [[nodiscard]] static QStringList defaultColorsText();  // Translated names of the default colors
    [[nodiscard]] static QVector<QColor> defaultColors();  // Default colors, same order as defaultColorsText()
    [[nodiscard]] static QString onedriveIconPathName();         // Resource path of the idle icon
    [[nodiscard]] static QString syncingOnedriveIconPathName();  // Resource path of the syncing icon
    [[nodiscard]] static QPixmap changeColorIcon(const QString &imageName, const QColor &color);
};
