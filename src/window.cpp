#include "window.h"

#include "iconinfo.h"
#include "morecolors.h"
#include "outputparser.h"

#include <QAction>
#include <QActionGroup>
#include <QApplication>
#include <QCloseEvent>
#include <QDateTime>
#include <QDebug>
#include <QDesktopServices>
#include <QDir>
#include <QGroupBox>
#include <QLocale>
#include <QMenu>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QSettings>
#include <QUrl>
#include <QVBoxLayout>

namespace {

constexpr auto kDefaultOnedriveProgram = "onedrive";
constexpr auto kDefaultOnedriveArguments = "--verbose --monitor";
constexpr int kProcessStopTimeoutMs = 5000;
constexpr int kMessageTimeoutMs = 5000;

QString expandHome(QString path)
{
    if (path.startsWith(QLatin1String("~/")))
        path.replace(0, 1, QDir::homePath());
    return path;
}

QString timestamp()
{
    return QDateTime::currentDateTime().toString(QLocale::system().dateTimeFormat(QLocale::ShortFormat));
}

}  // namespace

Window::Window(const QString &onedrivePath, const QString &onedriveArguments, QWidget *parent)
    : QDialog(parent)
    , m_onedrivePath(onedrivePath.isEmpty() ? QString::fromLatin1(kDefaultOnedriveProgram) : onedrivePath)
    , m_onedriveArguments(QProcess::splitCommand(
          onedriveArguments.isEmpty() ? QString::fromLatin1(kDefaultOnedriveArguments) : onedriveArguments))
{
    loadSettings();

    createEventsView();
    createActions();
    createTrayIcon();

    setWindowTitle(tr("Recent events"));
    resize(m_config.size);
    if (!m_config.pos.isNull())
        move(m_config.pos);

    startProcess();
    eventsInfo(tr("OneDrive started"));
}

Window::~Window()
{
    if (m_process->state() != QProcess::NotRunning) {
        m_process->terminate();
        m_process->waitForFinished(kProcessStopTimeoutMs);
    }
}

// ---------------------------------------------------------------------------
// onedrive process
// ---------------------------------------------------------------------------

void Window::startProcess()
{
    qDebug() << "Selected onedrive path:" << m_onedrivePath;
    qDebug() << "Selected onedrive args:" << m_onedriveArguments;

    m_process = new QProcess(this);
    m_process->setProgram(m_onedrivePath);
    m_process->setArguments(m_onedriveArguments);

    connect(m_process, &QProcess::readyReadStandardOutput, this, &Window::readStdOutput);
    connect(m_process, &QProcess::readyReadStandardError, this, &Window::readStdError);
    connect(m_process, &QProcess::errorOccurred, this, [this](QProcess::ProcessError) {
        eventsError(m_onedrivePath + QLatin1String(": ") + m_process->errorString());
    });

    m_process->start();
}

void Window::readStdOutput()
{
    if (!m_isSyncing) {
        m_statusAction->setText(tr("Synchronizing..."));
        changeTrayIcon(false, true);
        m_isSyncing = true;
    }

    m_stdoutBuffer += m_process->readAllStandardOutput();

    // Only handle complete lines; keep any trailing partial line for later.
    const int lastNewline = m_stdoutBuffer.lastIndexOf('\n');
    if (lastNewline < 0)
        return;

    const QString chunk = QString::fromLocal8Bit(m_stdoutBuffer.left(lastNewline));
    m_stdoutBuffer.remove(0, lastNewline + 1);

    const QStringList lines = chunk.split(QLatin1Char('\n'), Qt::SkipEmptyParts);
    for (const QString &line : lines)
        processLine(line);
}

void Window::processLine(const QString &line)
{
    using OutputParser::EventKind;

    const OutputParser::Event ev = OutputParser::parseLine(line);

    QString operation;
    switch (ev.kind) {
    case EventKind::None:
    case EventKind::SyncComplete:
        break;
    case EventKind::FreeSpace:
        if (ev.freeSpace >= 0)
            m_freeSpaceAction->setText(
                tr("Free space: ")
                + QLocale().formattedDataSize(ev.freeSpace, 2, QLocale::DataSizeTraditionalFormat));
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
        eventsOperation(operation, ev.fileName);

    if (ev.completesSync) {
        m_statusAction->setText(tr("Sync complete"));
        changeTrayIcon(false, false);
        m_isSyncing = false;
    }
}

void Window::readStdError()
{
    eventsError(QString::fromLocal8Bit(m_process->readAllStandardError()).trimmed());
}

void Window::suspend()
{
    m_process->terminate();
    m_process->waitForFinished(kProcessStopTimeoutMs);
    m_restartAction->setVisible(true);
    m_suspendAction->setVisible(false);
    m_isSyncing = false;
    changeTrayIcon(true, false);

    m_statusAction->setText(tr("Synchronization suspended"));
    eventsInfo(tr("Synchronization suspended"));
}

void Window::restart()
{
    m_stdoutBuffer.clear();
    m_process->start();
    m_suspendAction->setVisible(true);
    m_restartAction->setVisible(false);

    eventsInfo(tr("Synchronization restarted"));
}

// ---------------------------------------------------------------------------
// OneDrive folder
// ---------------------------------------------------------------------------

QString Window::onedriveSyncDir() const
{
    // Find the onedrive config file, honouring "--confdir <dir>" and "--confdir=<dir>".
    QString confDir;
    static const QString confdirOption = QStringLiteral("--confdir");
    for (int i = 0; i < m_onedriveArguments.size(); ++i) {
        const QString &arg = m_onedriveArguments.at(i);
        if (arg == confdirOption && i + 1 < m_onedriveArguments.size()) {
            confDir = m_onedriveArguments.at(i + 1);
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

void Window::openFolder()
{
    const QString syncDir = onedriveSyncDir();
    if (!syncDir.isEmpty())
        QDesktopServices::openUrl(QUrl::fromLocalFile(syncDir));
}

// ---------------------------------------------------------------------------
// Tray icon
// ---------------------------------------------------------------------------

void Window::defineTrayIcon(const QColor &color)
{
    m_config.iconColor = color;
    changeTrayIcon(true, false);
}

void Window::moreColors()
{
    MoreColorsDialog dialog(m_config.iconColor, this);
    if (dialog.exec() == QDialog::Accepted) {
        m_config.iconColor = dialog.colorValidated();
        changeTrayIcon(true, false);
    }
}

void Window::changeTrayIcon(bool forceChange, bool sync)
{
    // Do not change the tray icon if it is currently syncing and continues to sync
    if (!forceChange && m_isSyncing && sync)
        return;

    m_currentIconPath = (sync || (m_isSyncing && forceChange)) ? IconInfo::syncingOnedriveIconPathName()
                                                               : IconInfo::onedriveIconPathName();
    m_trayIcon->setIcon(IconInfo::changeColorIcon(m_currentIconPath, m_config.iconColor));
    saveSettings();
}

void Window::iconActivated(QSystemTrayIcon::ActivationReason reason)
{
    switch (reason) {
    case QSystemTrayIcon::Context:
    case QSystemTrayIcon::Unknown:
        break;
    case QSystemTrayIcon::Trigger:
    case QSystemTrayIcon::DoubleClick:
        // Left click toggles the "Recent events" window
        if (isVisible())
            hide();
        else
            showNormal();
        break;
    case QSystemTrayIcon::MiddleClick: {
        const qint64 pid = m_process->processId();
        if (pid > 0)
            showMessage(tr("OneDrive is running with the PID ") + QString::number(pid) + QLatin1String(".\n"));
        else
            showMessage(tr("OneDrive is not running by some reason. Please restart the program."));
        break;
    }
    }
}

void Window::showMessage(const QString &text)
{
    m_trayIcon->showMessage(tr("OneDrive"), text,
                            QIcon(IconInfo::changeColorIcon(m_currentIconPath, m_config.iconColor)),
                            kMessageTimeoutMs);
}

// ---------------------------------------------------------------------------
// Window / application
// ---------------------------------------------------------------------------

void Window::closeEvent(QCloseEvent *event)
{
    if (m_trayIcon->isVisible()) {
        m_config.size = size();
        m_config.pos = pos();
        saveSettings();
        hide();
        event->ignore();
    }
}

void Window::quit()
{
    m_process->terminate();
    m_process->waitForFinished(kProcessStopTimeoutMs);
    saveSettings();
    qApp->quit();
}

void Window::about()
{
    QMessageBox::about(
        this, tr("About"),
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
// Recent events log
// ---------------------------------------------------------------------------

void Window::appendEvent(const QString &html)
{
    m_events->appendHtml(QLatin1String("<p><span style=\"color:gray;\">") + timestamp() + QLatin1String(" </span>")
                         + html + QLatin1String("</p>"));
}

void Window::eventsInfo(const QString &info)
{
    appendEvent(QLatin1String("<span> ") + info.toHtmlEscaped() + QLatin1String("</span>"));
}

void Window::eventsError(const QString &error)
{
    if (error.isEmpty())
        return;
    appendEvent(QLatin1String("<span style=\"color:red;\"> ") + error.toHtmlEscaped() + QLatin1String("</span>"));
}

void Window::eventsOperation(const QString &operation, const QString &fileName)
{
    appendEvent(QLatin1String("<span style=\"color:#3b7dd8;\"> ") + operation.toHtmlEscaped() + QLatin1String(", <b>")
                + fileName.toHtmlEscaped() + QLatin1String("</b> </span>"));
}

// ---------------------------------------------------------------------------
// UI construction
// ---------------------------------------------------------------------------

void Window::createEventsView()
{
    m_events = new QPlainTextEdit;
    m_events->setReadOnly(true);
    m_events->setMaximumBlockCount(5000);

    auto *groupLayout = new QVBoxLayout;
    groupLayout->addWidget(m_events);

    auto *groupBox = new QGroupBox(tr("Recent events"));
    groupBox->setLayout(groupLayout);

    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->addWidget(groupBox);
}

void Window::createActions()
{
    m_freeSpaceAction = new QAction(tr("Free space: "), this);
    m_freeSpaceAction->setDisabled(true);

    m_statusAction = new QAction(tr("Not started"), this);
    m_statusAction->setDisabled(true);

    m_consoleAction = new QAction(tr("&Recent events"), this);
    connect(m_consoleAction, &QAction::triggered, this, &QWidget::showNormal);

    m_openFolderAction = new QAction(tr("&Open OneDrive folder"), this);
    connect(m_openFolderAction, &QAction::triggered, this, &Window::openFolder);

    m_restartAction = new QAction(tr("&Restart the synchronization"), this);
    connect(m_restartAction, &QAction::triggered, this, &Window::restart);
    m_restartAction->setVisible(false);

    m_suspendAction = new QAction(tr("&Suspend the synchronization"), this);
    connect(m_suspendAction, &QAction::triggered, this, &Window::suspend);

    m_iconColorGroup = new QActionGroup(this);
    bool defaultColorFound = false;
    const QVector<QColor> colors = IconInfo::defaultColors();
    const QStringList colorNames = IconInfo::defaultColorsText();
    for (int i = 0; i < colors.size(); ++i) {
        const QColor color = colors.at(i);
        auto *action = new QAction(colorNames.at(i), this);
        action->setCheckable(true);
        if (m_config.iconColor == color) {
            action->setChecked(true);
            defaultColorFound = true;
        }
        action->setIcon(IconInfo::changeColorIcon(IconInfo::syncingOnedriveIconPathName(), color));
        connect(action, &QAction::triggered, this, [this, color] { defineTrayIcon(color); });
        m_iconColorGroup->addAction(action);
    }

    auto *moreColorsAction = new QAction(tr("&More colors..."), this);
    moreColorsAction->setCheckable(true);
    moreColorsAction->setChecked(!defaultColorFound);
    connect(moreColorsAction, &QAction::triggered, this, &Window::moreColors);
    m_iconColorGroup->addAction(moreColorsAction);

    m_quitAction = new QAction(tr("&Quit OneDrive"), this);
    connect(m_quitAction, &QAction::triggered, this, &Window::quit);

    m_aboutAction = new QAction(tr("&About OneDrive"), this);
    connect(m_aboutAction, &QAction::triggered, this, &Window::about);
}

void Window::createTrayIcon()
{
    m_trayIconMenu = new QMenu(this);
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
    changeTrayIcon(true, false);
    m_trayIcon->setContextMenu(m_trayIconMenu);
    m_trayIcon->show();

    connect(m_trayIcon, &QSystemTrayIcon::activated, this, &Window::iconActivated);
}

// ---------------------------------------------------------------------------
// Settings
// QSettings uses the organization and application names set in main(); the
// file is $HOME/.config/onedrive_tray/onedrive_tray.conf.
// ---------------------------------------------------------------------------

void Window::loadSettings()
{
    QSettings settings;
    m_config.iconColor = settings.value(QStringLiteral("Tray/IconColor"), QColor(Qt::blue)).value<QColor>();
    settings.beginGroup(QStringLiteral("RecentEventWindow"));
    m_config.size = settings.value(QStringLiteral("Size"), QSize(400, 300)).toSize();
    m_config.pos = settings.value(QStringLiteral("Position"), QPoint(0, 0)).toPoint();
    settings.endGroup();
}

void Window::saveSettings() const
{
    QSettings settings;
    settings.setValue(QStringLiteral("Tray/IconColor"), m_config.iconColor);
    settings.beginGroup(QStringLiteral("RecentEventWindow"));
    settings.setValue(QStringLiteral("Size"), m_config.size);
    settings.setValue(QStringLiteral("Position"), m_config.pos);
    settings.endGroup();
}
