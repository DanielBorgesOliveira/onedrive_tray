#pragma once

#include <QString>
#include <QMetaType>
#include <QtGlobal>

// Parses the console output of the abraunegg onedrive client, one line at a
// time, into structured events. Contains no GUI code so it can be unit tested.
//
// Both the current client (v2.5, "Uploading new file: x ... done") and the
// older v2.4 output ("Uploading new file x ... done.") are understood.
namespace OutputParser {

enum class EventKind {
    None,             // Line carries nothing of interest
    FreeSpace,        // "Remaining Free Space: ..." (freeSpace is set when known)
    SyncComplete,     // A sync pass finished (possibly with failures or interrupted)
    CreateLocalDir,   // Local directory created
    CreateRemoteDir,  // Directory created on OneDrive
    Rename,           // Item moved/renamed
    Delete,           // Item deleted, locally or online
    Upload,           // File uploaded
    Download,         // File downloaded
};

struct Event {
    EventKind kind = EventKind::None;
    QString fileName;            // File/directory concerned, if any
    qint64 freeSpace = -1;       // Bytes, only for EventKind::FreeSpace; -1 if unknown
    bool failed = false;         // The operation failed ("... failed!")
    bool completesSync = false;  // True if this line means syncing is done
};

[[nodiscard]] Event parseLine(const QString &line);

}  // namespace OutputParser

Q_DECLARE_METATYPE(OutputParser::Event)
