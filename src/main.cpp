#include "config.h"
#include "iconinfo.h"
#include "trayapp.h"

#include <QApplication>
#include <QCommandLineParser>
#include <QDebug>
#include <QLibraryInfo>
#include <QLocale>
#include <QMessageBox>
#include <QSystemTrayIcon>
#include <QTranslator>

namespace {

QString qtTranslationsPath()
{
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    return QLibraryInfo::path(QLibraryInfo::TranslationsPath);
#else
    return QLibraryInfo::location(QLibraryInfo::TranslationsPath);
#endif
}

}  // namespace

int main(int argc, char *argv[])
{
#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
    QApplication::setAttribute(Qt::AA_UseHighDpiPixmaps);
    QApplication::setAttribute(Qt::AA_EnableHighDpiScaling);
#endif

    QApplication app(argc, argv);
    QApplication::setOrganizationName(QStringLiteral("onedrive_tray"));
    QApplication::setApplicationName(QStringLiteral("onedrive_tray"));
    QApplication::setApplicationDisplayName(QStringLiteral("System tray for OneDrive"));
    QApplication::setApplicationVersion(QStringLiteral(ONEDRIVE_TRAY_VERSION));
    QApplication::setWindowIcon(QIcon(IconInfo::onedriveIconPathName()));
    QApplication::setQuitOnLastWindowClosed(false);

    // Command line
    QCommandLineParser parser;
    parser.setApplicationDescription(QStringLiteral("Run and control OneDrive from the system tray"));
    parser.addHelpOption();
    parser.addVersionOption();
    const QCommandLineOption onedrivePathOption({QStringLiteral("p"), QStringLiteral("onedrive-path")},
                                                QStringLiteral("Path to the OneDrive program"),
                                                QStringLiteral("path"));
    const QCommandLineOption onedriveArgsOption({QStringLiteral("a"), QStringLiteral("onedrive-args")},
                                                QStringLiteral("Arguments passed to OneDrive"),
                                                QStringLiteral("args"));
    const QCommandLineOption silentFailOption({QStringLiteral("s"), QStringLiteral("silent-fail")},
                                              QStringLiteral("No error message displayed when no system tray is detected"));
    parser.addOptions({onedrivePathOption, onedriveArgsOption, silentFailOption});
    parser.process(app);

    // Translations of Qt's own widgets (QColorDialog for example)
    QTranslator qtTranslator;
    if (qtTranslator.load(QLocale(), QStringLiteral("qt"), QStringLiteral("_"), qtTranslationsPath()))
        QApplication::installTranslator(&qtTranslator);

    // Translations of the application, embedded in the binary under :/i18n.
    // A .qm file placed next to the binary takes precedence, which makes it easy
    // to try out a new translation without rebuilding.
    QTranslator appTranslator;
    if (appTranslator.load(QLocale(), QApplication::applicationName(), QStringLiteral("_"),
                           QApplication::applicationDirPath())
        || appTranslator.load(QLocale(), QApplication::applicationName(), QStringLiteral("_"),
                              QStringLiteral(":/i18n"))) {
        QApplication::installTranslator(&appTranslator);
    } else {
        qDebug().noquote() << "Translation not found for" << QLocale::languageToString(QLocale().language())
                           << "language" << QLocale().uiLanguages();
    }

    if (!QSystemTrayIcon::isSystemTrayAvailable()) {
        if (!parser.isSet(silentFailOption)) {
            QMessageBox::critical(nullptr, QObject::tr("OneDrive"),
                                  QObject::tr("I couldn't detect any system tray on this system."));
        }
        return 1;
    }

    TrayApp trayApp(parser.value(onedrivePathOption), parser.value(onedriveArgsOption));
    return QApplication::exec();
}
