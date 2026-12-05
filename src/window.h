#pragma once

#include <QColor>
#include <QDialog>
#include <QPoint>
#include <QProcess>
#include <QSize>
#include <QStringList>
#include <QSystemTrayIcon>

class QAction;
class QActionGroup;
class QCloseEvent;
class QMenu;
class QPlainTextEdit;

// Persistent user settings, stored in ~/.config/onedrive_tray/onedrive_tray.conf
struct AppConfiguration
{
    QColor iconColor = Qt::blue;
    QSize size{400, 300};
    QPoint pos;
};

// The "Recent events" window. It also owns the tray icon, its menu and the
// onedrive child process.
class Window : public QDialog
{
    Q_OBJECT

public:
    Window(const QString &onedrivePath, const QString &onedriveArguments, QWidget *parent = nullptr);
    ~Window() override;

protected:
    void closeEvent(QCloseEvent *event) override;

private:
    void createEventsView();
    void createActions();
    void createTrayIcon();

    void startProcess();
    void readStdOutput();
    void readStdError();
    void processLine(const QString &line);

    void iconActivated(QSystemTrayIcon::ActivationReason reason);
    void showMessage(const QString &text);
    void openFolder();
    void restart();
    void suspend();
    void quit();
    void about();
    void defineTrayIcon(const QColor &color);
    void moreColors();
    void changeTrayIcon(bool forceChange, bool sync);

    void loadSettings();
    void saveSettings() const;

    void eventsInfo(const QString &info);
    void eventsError(const QString &error);
    void eventsOperation(const QString &operation, const QString &fileName);
    void appendEvent(const QString &html);

    [[nodiscard]] QString onedriveSyncDir() const;

    QString m_onedrivePath;
    QStringList m_onedriveArguments;

    AppConfiguration m_config;
    bool m_isSyncing = false;
    QByteArray m_stdoutBuffer;  // Partial line not yet terminated by '\n'
    QString m_currentIconPath;

    QProcess *m_process = nullptr;
    QPlainTextEdit *m_events = nullptr;
    QSystemTrayIcon *m_trayIcon = nullptr;
    QMenu *m_trayIconMenu = nullptr;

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
