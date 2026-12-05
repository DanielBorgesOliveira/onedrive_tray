#pragma once

#include <QString>
#include <QtGlobal>

// Parses the console output of the abraunegg onedrive client, one line at a
// time, into structured events. Contains no GUI code so it can be unit tested.
namespace OutputParser {

enum class EventKind {
    None,             // Line carries nothing of interest
    FreeSpace,        // "Remaining free space ..." (freeSpace is set)
    SyncComplete,     // A sync pass finished
    CreateLocalDir,   // Local directory created
    CreateRemoteDir,  // Directory created on OneDrive
    Rename,           // Item moved/renamed
    Delete,           // Item deleted
    Upload,           // File upload started
    Download,         // File download started
};

struct Event {
    EventKind kind = EventKind::None;
    QString fileName;       // File/directory concerned, if any
    qint64 freeSpace = -1;  // Bytes, only for EventKind::FreeSpace
    bool completesSync = false;  // True if this line means syncing is done
};

[[nodiscard]] Event parseLine(const QString &line);

}  // namespace OutputParser
