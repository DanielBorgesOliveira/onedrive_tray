#include "trayapp.h"

#include "eventlogwindow.h"
#include "iconinfo.h"
#include "morecolors.h"
#include "onedriveprocess.h"
#include "outputparser.h"

#include <QAction>
#include <QActionGroup>
#include <QApplication>
#include <QDesktopServices>
#include <QDir>
#include <QLocale>
#include <QMenu>
#include <QMessageBox>
#include <QProcess>
#include <QSettings>
#include <QUrl>

namespace {

constexpr auto kDefaultOnedriveProgram = "onedrive";
constexpr auto kDefaultOnedriveArguments = "--verbose --monitor";
constexpr int kMessageTimeoutMs = 5000;

QString expandHome(QString path)
{
    if (path.startsWith(QLatin1String("~/")))
        path.replace(0, 1, QDir::homePath());
    return path;
}

}  // namespace

TrayApp::TrayApp(const QString &onedrivePath, const QString &onedriveArguments, QObject *parent)
    : QObject(parent)
    , m_settings(AppSettings::load())
    , m_window(std::make_unique<EventLogWindow>())
{
    m_onedrive = new OnedriveProcess(
        onedrivePath.isEmpty() ? QString::fromLatin1(kDefaultOnedriveProgram) : onedrivePath,
        QProcess::splitCommand(onedriveArguments.isEmpty() ? QString::fromLatin1(kDefaultOnedriveArguments)
                                                           : onedriveArguments),
        this);
    connect(m_onedrive, &OnedriveProcess::outputReceived, this, &TrayApp::onOutputReceived);
    connect(m_onedrive, &OnedriveProcess::eventParsed, this, &TrayApp::onEvent);
    connect(m_onedrive, &OnedriveProcess::errorOutput, m_window.get(), &EventLogWindow::addError);
    connect(m_onedrive, &OnedriveProcess::stopped, this, &TrayApp::onStopped);
    connect(m_onedrive, &OnedriveProcess::exitedUnexpectedly, this, &TrayApp::onExitedUnexpectedly);

    m_window->resize(m_settings.windowSize);
    if (!m_settings.windowPos.isNull())
        m_window->move(m_settings.windowPos);
    connect(m_window.get(), &EventLogWindow::hidden, this, &TrayApp::saveSettings);

    createActions();
    createTrayIcon();

    m_onedrive->start();
    setSyncState(SyncState::Idle);
    m_trayIcon->show();  // Only once it has an icon, or some trays show nothing
    m_window->addInfo(tr("OneDrive started"));
}

TrayApp::~TrayApp() = default;

// ---------------------------------------------------------------------------
// onedrive client
// ---------------------------------------------------------------------------

void TrayApp::onOutputReceived()
{
    if (m_syncState == SyncState::Idle)
        setSyncState(SyncState::Syncing);
}

void TrayApp::onEvent(const OutputParser::Event &event)
{
    using OutputParser::EventKind;

    QString operation;
    switch (event.kind) {
    case EventKind::None:
    case EventKind::SyncComplete:
        break;
    case EventKind::FreeSpace:
        if (event.freeSpace >= 0)
            m_freeSpaceAction->setText(
                tr("Free space: ")
                + QLocale().formattedDataSize(event.freeSpace, 2, QLocale::DataSizeTraditionalFormat));
        break;
    case EventKind::CreateLocalDir:
        operation = tr("Creating local directory");
        break;
    case EventKind::CreateRemoteDir:
        operation = tr("Create directory");
        break;
    case EventKind::Rename:
        operation = tr("Rename");
        break;
    case EventKind::Delete:
        operation = tr("Deleting");
        break;
    case EventKind::Upload:
        operation = tr("Uploading");
        break;
    case EventKind::Download:
        operation = tr("Downloading");
        break;
    }

    if (!operation.isEmpty())
        m_window->addOperation(operation, event.fileName, event.failed);

    if (event.completesSync && m_syncState == SyncState::Syncing)
        setSyncState(SyncState::Idle);
}

void TrayApp::onStopped()
{
    if (m_quitting) {
        qApp->quit();
        return;
    }
    setSyncState(SyncState::Stopped);
    m_statusAction->setText(tr("Synchronization suspended"));
    m_window->addInfo(tr("Synchronization suspended"));
}

void TrayApp::onExitedUnexpectedly(const QString &reason)
{
    if (m_quitting) {
        qApp->quit();
        return;
    }
    setSyncState(SyncState::Stopped);
    m_statusAction->setText(tr("OneDrive is not running"));
    m_window->addError(reason);
    showMessage(reason + QLatin1Char('\n') + tr("Use \"Restart the synchronization\" to start it again."));
}

void TrayApp::suspend()
{
    m_suspendAction->setEnabled(false);
    m_onedrive->stop();
}

void TrayApp::restart()
{
    m_onedrive->start();
    setSyncState(SyncState::Idle);
    m_statusAction->setText(tr("Synchronization restarted"));
    m_window->addInfo(tr("Synchronization restarted"));
}

void TrayApp::setSyncState(SyncState state)
{
    const bool wasSyncing = m_syncState == SyncState::Syncing;
    m_syncState = state;
    const bool running = state != SyncState::Stopped;
    m_restartAction->setVisible(!running);
    m_suspendAction->setVisible(running);
    m_suspendAction->setEnabled(running);
    if (state == SyncState::Syncing)
        m_statusAction->setText(tr("Synchronizing..."));
    else if (state == SyncState::Idle && wasSyncing)
        m_statusAction->setText(tr("Sync complete"));
    updateTrayIcon();
}

// ---------------------------------------------------------------------------
// OneDrive folder
// ---------------------------------------------------------------------------

QString TrayApp::onedriveSyncDir() const
{
    // Find the onedrive config file, honouring "--confdir <dir>" and "--confdir=<dir>".
    const QStringList arguments = m_onedrive->arguments();
    QString confDir;
    static const QString confdirOption = QStringLiteral("--confdir");
    for (int i = 0; i < arguments.size(); ++i) {
        const QString &arg = arguments.at(i);
        if (arg == confdirOption && i + 1 < arguments.size()) {
            confDir = arguments.at(i + 1);
            break;
        }
        if (arg.startsWith(confdirOption + QLatin1Char('='))) {
            confDir = arg.mid(confdirOption.size() + 1);
            break;
        }
    }
    if (confDir.isEmpty())
        confDir = QDir::homePath() + QLatin1String("/.config/onedrive");

    const QString configFile = expandHome(confDir.remove(QLatin1Char('"'))) + QLatin1String("/config");
    const QSettings settings(configFile, QSettings::IniFormat);
    return expandHome(settings.value(QStringLiteral("sync_dir"), QStringLiteral("~/OneDrive")).toString());
}

void TrayApp::openFolder()
{
    const QString syncDir = onedriveSyncDir();
    if (!syncDir.isEmpty())
        QDesktopServices::openUrl(QUrl::fromLocalFile(syncDir));
}

// ---------------------------------------------------------------------------
// Tray icon
// ---------------------------------------------------------------------------

void TrayApp::setIconColor(const QColor &color)
{
    m_settings.iconColor = color;
    updateTrayIcon();
    saveSettings();
}

void TrayApp::moreColors()
{
    MoreColorsDialog dialog(m_settings.iconColor, m_window.get());
    if (dialog.exec() == QDialog::Accepted)
        setIconColor(dialog.colorValidated());
}

void TrayApp::updateTrayIcon()
{
    m_currentIconPath = m_syncState == SyncState::Syncing ? IconInfo::syncingOnedriveIconPathName()
                                                          : IconInfo::onedriveIconPathName();
    m_trayIcon->setIcon(IconInfo::changeColorIcon(m_currentIconPath, m_settings.iconColor));
}

void TrayApp::iconActivated(QSystemTrayIcon::ActivationReason reason)
{
    switch (reason) {
    case QSystemTrayIcon::Context:
    case QSystemTrayIcon::Unknown:
        break;
    case QSystemTrayIcon::Trigger:
    case QSystemTrayIcon::DoubleClick:
        // Left click toggles the "Recent events" window
        if (m_window->isVisible())
            m_window->close();
        else
            showEventsWindow();
        break;
    case QSystemTrayIcon::MiddleClick: {
        const qint64 pid = m_onedrive->pid();
        if (pid > 0)
            showMessage(tr("OneDrive is running with the PID ") + QString::number(pid) + QLatin1String(".\n"));
        else
            showMessage(tr("OneDrive is not running by some reason. Please restart the program."));
        break;
    }
    }
}

void TrayApp::showMessage(const QString &text)
{
    m_trayIcon->showMessage(tr("OneDrive"), text,
                            QIcon(IconInfo::changeColorIcon(m_currentIconPath, m_settings.iconColor)),
                            kMessageTimeoutMs);
}

void TrayApp::showEventsWindow()
{
    m_window->showNormal();
    m_window->raise();
    m_window->activateWindow();
}

// ---------------------------------------------------------------------------
// Application
// ---------------------------------------------------------------------------

void TrayApp::saveSettings()
{
    m_settings.windowSize = m_window->size();
    m_settings.windowPos = m_window->pos();
    m_settings.save();
}

void TrayApp::quit()
{
    saveSettings();
    m_quitting = true;
    m_trayIcon->hide();
    m_window->hide();
    m_onedrive->stop();  // quits from onStopped() once the client has exited
}

void TrayApp::about()
{
    QMessageBox::about(
        m_window.get(), tr("About"),
        QLatin1String("<b>") + qApp->applicationName() + QLatin1Char(' ') + qApp->applicationVersion()
            + QLatin1String("</b><br><br>")
            + tr("Run and control OneDrive from the system tray.<br>"
                 "This is a simple program to create a system tray icon and display program status for onedrive "
                 "client developed by abraunegg.<br><br>"

                 "To see the sincronization progress, change icon color, open onedriver, etc. you can click in the "
                 "icon on system tray.<br><br>"

                 "The program was written in C++ using lib Qt %1.<br><br>"
                 "To use the program you must first compile and install the onedrive client available at "
                 "https://github.com/abraunegg/onedrive.<br><br>"
                 "So many thanks to<ul>"
                 "<li>abraunegg (https://github.com/abraunegg/onedrive)</li>"
                 "<li>Daniel Borges Oliveira who developed the first version of this program "
                 "(https://github.com/DanielBorgesOliveira/onedrive_tray)</li></ul><br>"
                 "Feel free to clone and improve this program (https://github.com/DanielBorgesOliveira/onedrive_tray).<br>")
                  .arg(QLatin1String(qVersion())));
}

// ---------------------------------------------------------------------------
// UI construction
// ---------------------------------------------------------------------------

void TrayApp::createActions()
{
    m_freeSpaceAction = new QAction(tr("Free space: "), this);
    m_freeSpaceAction->setDisabled(true);

    m_statusAction = new QAction(tr("Not started"), this);
    m_statusAction->setDisabled(true);

    m_consoleAction = new QAction(tr("&Recent events"), this);
    connect(m_consoleAction, &QAction::triggered, this, &TrayApp::showEventsWindow);

    m_openFolderAction = new QAction(tr("&Open OneDrive folder"), this);
    connect(m_openFolderAction, &QAction::triggered, this, &TrayApp::openFolder);

    m_restartAction = new QAction(tr("&Restart the synchronization"), this);
    connect(m_restartAction, &QAction::triggered, this, &TrayApp::restart);
    m_restartAction->setVisible(false);

    m_suspendAction = new QAction(tr("&Suspend the synchronization"), this);
    connect(m_suspendAction, &QAction::triggered, this, &TrayApp::suspend);

    m_iconColorGroup = new QActionGroup(this);
    bool defaultColorFound = false;
    const QVector<QColor> colors = IconInfo::defaultColors();
    const QStringList colorNames = IconInfo::defaultColorsText();
    for (int i = 0; i < colors.size(); ++i) {
        const QColor color = colors.at(i);
        auto *action = new QAction(colorNames.at(i), this);
        action->setCheckable(true);
        if (m_settings.iconColor == color) {
            action->setChecked(true);
            defaultColorFound = true;
        }
        action->setIcon(IconInfo::changeColorIcon(IconInfo::syncingOnedriveIconPathName(), color));
        connect(action, &QAction::triggered, this, [this, color] { setIconColor(color); });
        m_iconColorGroup->addAction(action);
    }

    auto *moreColorsAction = new QAction(tr("&More colors..."), this);
    moreColorsAction->setCheckable(true);
    moreColorsAction->setChecked(!defaultColorFound);
    connect(moreColorsAction, &QAction::triggered, this, &TrayApp::moreColors);
    m_iconColorGroup->addAction(moreColorsAction);

    m_quitAction = new QAction(tr("&Quit OneDrive"), this);
    connect(m_quitAction, &QAction::triggered, this, &TrayApp::quit);

    m_aboutAction = new QAction(tr("&About OneDrive"), this);
    connect(m_aboutAction, &QAction::triggered, this, &TrayApp::about);
}

void TrayApp::createTrayIcon()
{
    m_trayIconMenu = std::make_unique<QMenu>();
    m_trayIconMenu->addAction(m_freeSpaceAction);
    m_trayIconMenu->addAction(m_statusAction);
    m_trayIconMenu->addSeparator();
    m_trayIconMenu->addAction(m_consoleAction);
    m_trayIconMenu->addAction(m_openFolderAction);
    m_trayIconMenu->addAction(m_restartAction);
    m_trayIconMenu->addAction(m_suspendAction);
    m_trayIconMenu->addSeparator();
    QMenu *colorMenu = m_trayIconMenu->addMenu(tr("Icon color"));
    colorMenu->addActions(m_iconColorGroup->actions());
    m_trayIconMenu->addSeparator();
    m_trayIconMenu->addAction(m_quitAction);
    m_trayIconMenu->addAction(m_aboutAction);

    m_trayIcon = new QSystemTrayIcon(this);
    m_trayIcon->setContextMenu(m_trayIconMenu.get());
    connect(m_trayIcon, &QSystemTrayIcon::activated, this, &TrayApp::iconActivated);
}
