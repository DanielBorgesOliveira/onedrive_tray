#pragma once

#include <QColor>
#include <QPoint>
#include <QSize>

// Persistent user settings, stored in ~/.config/onedrive_tray/onedrive_tray.conf
// (QSettings uses the organization and application names set in main()).
struct AppSettings
{
    QColor iconColor = Qt::blue;
    QSize windowSize{400, 300};
    QPoint windowPos;  // Null: let the window manager place the window

    [[nodiscard]] static AppSettings load();
    void save() const;
};
