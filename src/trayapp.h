#pragma once

#include "settings.h"

#include <QObject>
#include <QSystemTrayIcon>

#include <memory>

class EventLogWindow;
class OnedriveProcess;
class QAction;
class QActionGroup;
class QMenu;

namespace OutputParser {
struct Event;
}

// The application: the tray icon and its menu, wired to the onedrive client
// (OnedriveProcess) and the "Recent events" window (EventLogWindow).
class TrayApp : public QObject
{
    Q_OBJECT

public:
    TrayApp(const QString &onedrivePath, const QString &onedriveArguments, QObject *parent = nullptr);
    ~TrayApp() override;

private:
    enum class SyncState { Stopped, Idle, Syncing };

    void createActions();
    void createTrayIcon();

    void onOutputReceived();
    void onEvent(const OutputParser::Event &event);
    void onStopped();
    void onExitedUnexpectedly(const QString &reason);

    void setSyncState(SyncState state);
    void updateTrayIcon();
    void setIconColor(const QColor &color);

    void iconActivated(QSystemTrayIcon::ActivationReason reason);
    void showMessage(const QString &text);
    void showEventsWindow();
    void openFolder();
    void restart();
    void suspend();
    void quit();
    void about();
    void moreColors();
    void saveSettings();

    [[nodiscard]] QString onedriveSyncDir() const;

    AppSettings m_settings;
    SyncState m_syncState = SyncState::Stopped;
    bool m_quitting = false;
    QString m_currentIconPath;

    std::unique_ptr<EventLogWindow> m_window;
    std::unique_ptr<QMenu> m_trayIconMenu;
    OnedriveProcess *m_onedrive = nullptr;
    QSystemTrayIcon *m_trayIcon = nullptr;

    QAction *m_freeSpaceAction = nullptr;
    QAction *m_statusAction = nullptr;
    QAction *m_consoleAction = nullptr;
    QAction *m_openFolderAction = nullptr;
    QAction *m_restartAction = nullptr;
    QAction *m_suspendAction = nullptr;
    QActionGroup *m_iconColorGroup = nullptr;
    QAction *m_quitAction = nullptr;
    QAction *m_aboutAction = nullptr;
};
