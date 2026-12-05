#include "outputparser.h"

#include <QRegularExpression>

namespace OutputParser {

namespace {

QString stripTrailingEllipsis(QString name)
{
    if (name.endsWith(QLatin1String(" ...")))
        name.chop(4);
    return name;
}

}  // namespace

Event parseLine(const QString &line)
{
    static const QRegularExpression numberRe(QStringLiteral("([0-9]+)"));
    static const QRegularExpression movingRe(QStringLiteral("^Moving (.+) to (.+)$"));
    static const QRegularExpression transferRe(QStringLiteral(
        "Downloading file|Downloading new file|Downloading modified file|"
        "Uploading file|Uploading new file|Uploading modified file|Deleting item"));
    static const QRegularExpression deleteRe(QStringLiteral("( item from OneDrive:| item) (.+)$"));
    static const QRegularExpression uploadRe(QStringLiteral(
        "(Uploading file|Uploading new file|Uploading modified file) (.+) \\.\\.\\."));
    static const QRegularExpression downloadRe(QStringLiteral(
        "(Downloading file|Downloading new file|Downloading modified file) (.+) \\.\\.\\."));

    static const QString createLocalPrefix = QStringLiteral("Creating local directory: ");
    static const QString createRemotePrefix = QStringLiteral("Successfully created the remote directory ");
    static const QString onOneDriveSuffix = QStringLiteral(" on OneDrive");

    Event ev;

    if (line.contains(QLatin1String("remaining free space"), Qt::CaseInsensitive)) {
        ev.kind = EventKind::FreeSpace;
        ev.completesSync = true;
        if (const auto m = numberRe.match(line); m.hasMatch())
            ev.freeSpace = m.captured(1).toLongLong();
    } else if (line.contains(QLatin1String("Sync with OneDrive is complete"))
               || line.contains(QLatin1String("Monitored directory removed"))) {
        ev.kind = EventKind::SyncComplete;
        ev.completesSync = true;
    } else if (line.startsWith(createLocalPrefix)) {
        ev.kind = EventKind::CreateLocalDir;
        ev.completesSync = true;
        ev.fileName = line.mid(createLocalPrefix.size());
    } else if (line.startsWith(createRemotePrefix)) {
        ev.kind = EventKind::CreateRemoteDir;
        ev.completesSync = true;
        ev.fileName = line.mid(createRemotePrefix.size());
        if (ev.fileName.endsWith(onOneDriveSuffix))
            ev.fileName.chop(onOneDriveSuffix.size());
    } else if (line.startsWith(QLatin1String("Moving "))) {
        ev.kind = EventKind::Rename;
        ev.completesSync = true;
        if (const auto m = movingRe.match(line); m.hasMatch())
            ev.fileName = m.captured(1) + QLatin1String(" --> ") + m.captured(2);
    } else if (line.contains(transferRe)) {
        if (line.contains(QLatin1String("Deleting"))) {
            ev.kind = EventKind::Delete;
            ev.completesSync = true;
            if (const auto m = deleteRe.match(line); m.hasMatch())
                ev.fileName = m.captured(2);
        } else if (line.contains(QLatin1String("Uploading"))) {
            ev.kind = EventKind::Upload;
            if (const auto m = uploadRe.match(line); m.hasMatch())
                ev.fileName = stripTrailingEllipsis(m.captured(2));
        } else {
            ev.kind = EventKind::Download;
            if (const auto m = downloadRe.match(line); m.hasMatch())
                ev.fileName = stripTrailingEllipsis(m.captured(2));
        }
    }

    return ev;
}

}  // namespace OutputParser
