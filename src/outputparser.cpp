#include "outputparser.h"

#include <QRegularExpression>

namespace OutputParser {

namespace {

// v2.5 prefixes some online paths with "./"
QString cleanPath(QString path)
{
    path = path.trimmed();
    if (path.startsWith(QLatin1String("./")))
        path.remove(0, 2);
    return path;
}

bool isFailure(const QString &outcome)
{
    return outcome.contains(QLatin1String("fail"), Qt::CaseInsensitive);
}

}  // namespace

Event parseLine(const QString &rawLine)
{
    // "Remaining Free Space:  1 GB (1073741824 bytes)" (v2.5) or "Remaining free space: 1073741824" (v2.4)
    static const QRegularExpression freeSpaceRe(QStringLiteral("^Remaining Free Space:\\s*(.*)$"),
                                                QRegularExpression::CaseInsensitiveOption);
    static const QRegularExpression bytesRe(QStringLiteral("\\(([0-9]+) bytes\\)"));
    static const QRegularExpression plainNumberRe(QStringLiteral("^([0-9]+)$"));

    // "Sync with Microsoft OneDrive is complete", "... has completed, however ...",
    // "... was interrupted ...", and the v2.4 "Sync with OneDrive is complete".
    static const QRegularExpression syncDoneRe(
        QStringLiteral("^Sync with (Microsoft )?OneDrive (is complete|has completed|was interrupted)"));

    // "Uploading new file: a.txt ... done", "Downloading file Pictures/cat.jpg ... done."
    static const QRegularExpression transferRe(QStringLiteral(
        "^(Uploading|Downloading) (new |modified )?file:? (.+?) \\.\\.\\.\\s*(.*)$"));

    // v2.5: "Deleting item from Microsoft OneDrive: x", "Deleting local file: x",
    // "Deleting online folder from Microsoft OneDrive: ./x"; v2.4: "Deleting item x",
    // "Deleting item from OneDrive: x".
    static const QRegularExpression deleteRe(QStringLiteral(
        "^Deleting (?:item from (?:Microsoft )?OneDrive:|online (?:file|folder) from Microsoft OneDrive:"
        "|local (?:file|directory):|item) (.+)$"));
    static const QRegularExpression recycleBinRe(
        QStringLiteral("^Moving this local (?:file|directory) to the configured 'Recycle Bin': (.+)$"));
    static const QRegularExpression movingRe(QStringLiteral("^Moving (.+) to (.+)$"));
    static const QRegularExpression remoteDirRe(
        QStringLiteral("^Successfully created the remote directory (.+?) on (?:Microsoft )?OneDrive$"));

    static const QString createLocalPrefix = QStringLiteral("Creating local directory: ");

    const QString line = rawLine.trimmed();
    Event ev;

    if (const auto m = freeSpaceRe.match(line); m.hasMatch()) {
        ev.kind = EventKind::FreeSpace;
        const QString value = m.captured(1).trimmed();
        if (const auto b = bytesRe.match(value); b.hasMatch())
            ev.freeSpace = b.captured(1).toLongLong();
        else if (const auto n = plainNumberRe.match(value); n.hasMatch())
            ev.freeSpace = n.captured(1).toLongLong();
        else if (value.startsWith(QLatin1String("0 ")))
            ev.freeSpace = 0;
    } else if (syncDoneRe.match(line).hasMatch() || line.contains(QLatin1String("Monitored directory removed"))) {
        ev.kind = EventKind::SyncComplete;
        ev.completesSync = true;
    } else if (const auto m = transferRe.match(line); m.hasMatch()) {
        ev.kind = m.captured(1) == QLatin1String("Uploading") ? EventKind::Upload : EventKind::Download;
        ev.fileName = cleanPath(m.captured(3));
        ev.failed = isFailure(m.captured(4));
    } else if (line.startsWith(createLocalPrefix)) {
        ev.kind = EventKind::CreateLocalDir;
        ev.fileName = cleanPath(line.mid(createLocalPrefix.size()));
    } else if (const auto m = remoteDirRe.match(line); m.hasMatch()) {
        ev.kind = EventKind::CreateRemoteDir;
        ev.fileName = cleanPath(m.captured(1));
    } else if (const auto m = deleteRe.match(line); m.hasMatch()) {
        ev.kind = EventKind::Delete;
        ev.fileName = cleanPath(m.captured(1));
    } else if (const auto m = recycleBinRe.match(line); m.hasMatch()) {
        ev.kind = EventKind::Delete;
        ev.fileName = cleanPath(m.captured(1));
    } else if (const auto m = movingRe.match(line); m.hasMatch()) {
        ev.kind = EventKind::Rename;
        ev.fileName = cleanPath(m.captured(1)) + QLatin1String(" --> ") + cleanPath(m.captured(2));
    }

    return ev;
}

}  // namespace OutputParser
