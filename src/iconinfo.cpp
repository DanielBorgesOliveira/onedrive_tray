#include "iconinfo.h"

#include <QPainter>

QStringList IconInfo::defaultColorsText()
{
    return {tr("Blue"), tr("White"), tr("Red"), tr("Green"), tr("Black")};
}

QVector<QColor> IconInfo::defaultColors()
{
    return {Qt::blue, Qt::white, Qt::red, Qt::green, Qt::black};
}

QString IconInfo::onedriveIconPathName()
{
    return QStringLiteral(":/images/OneDrive.svg");
}

QString IconInfo::syncingOnedriveIconPathName()
{
    return QStringLiteral(":/images/OneDrive-sync.svg");
}

QPixmap IconInfo::changeColorIcon(const QString &imageName, const QColor &color)
{
    QPixmap pixmap(imageName);
    QPainter painter(&pixmap);
    painter.setCompositionMode(QPainter::CompositionMode_SourceIn);
    painter.fillRect(pixmap.rect(), color);
    painter.end();
    return pixmap;
}
