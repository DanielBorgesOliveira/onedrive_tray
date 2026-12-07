#include "outputparser.h"

#include <QtTest>

using OutputParser::EventKind;
using OutputParser::parseLine;

class TestOutputParser : public QObject
{
    Q_OBJECT

private slots:
    void ignoresUnrelatedLines()
    {
        const auto ev = parseLine(QStringLiteral("Initializing the Synchronization Engine ..."));
        QCOMPARE(ev.kind, EventKind::None);
        QVERIFY(!ev.completesSync);
    }

    void freeSpace_data()
    {
        QTest::addColumn<QString>("line");
        QTest::addColumn<qint64>("bytes");
        QTest::newRow("v2.5") << QStringLiteral("Remaining Free Space:  1 GB (1073741824 bytes)") << qint64(1073741824);
        QTest::newRow("v2.5 zero") << QStringLiteral("Remaining Free Space:  0 KB") << qint64(0);
        QTest::newRow("v2.5 unknown") << QStringLiteral("Remaining Free Space:  Not Available") << qint64(-1);
        QTest::newRow("v2.4") << QStringLiteral("Remaining Free Space: 1073741824") << qint64(1073741824);
    }

    void freeSpace()
    {
        QFETCH(QString, line);
        QFETCH(qint64, bytes);
        const auto ev = parseLine(line);
        QCOMPARE(ev.kind, EventKind::FreeSpace);
        QCOMPARE(ev.freeSpace, bytes);
        QVERIFY(!ev.completesSync);  // v2.5 prints it at the start of a sync
    }

    void freeSpaceLookalikesAreIgnored()
    {
        QCOMPARE(parseLine(QStringLiteral("Free Space Reservation:  50 MB")).kind, EventKind::None);
    }

    void syncComplete_data()
    {
        QTest::addColumn<QString>("line");
        QTest::newRow("v2.5") << QStringLiteral("Sync with Microsoft OneDrive is complete");
        QTest::newRow("v2.5 failures")
            << QStringLiteral("Sync with Microsoft OneDrive has completed, however there are items that failed to sync.");
        QTest::newRow("v2.5 interrupted") << QStringLiteral("Sync with Microsoft OneDrive was interrupted before completion.");
        QTest::newRow("v2.4") << QStringLiteral("Sync with OneDrive is complete");
        QTest::newRow("monitor") << QStringLiteral("[M] Monitored directory removed: x");
    }

    void syncComplete()
    {
        QFETCH(QString, line);
        const auto ev = parseLine(line);
        QCOMPARE(ev.kind, EventKind::SyncComplete);
        QVERIFY(ev.completesSync);
    }

    void createLocalDirectory()
    {
        const auto ev = parseLine(QStringLiteral("Creating local directory: Documents/New"));
        QCOMPARE(ev.kind, EventKind::CreateLocalDir);
        QCOMPARE(ev.fileName, QStringLiteral("Documents/New"));
    }

    void createRemoteDirectory_data()
    {
        QTest::addColumn<QString>("line");
        QTest::newRow("v2.5") << QStringLiteral("Successfully created the remote directory Documents/New on Microsoft OneDrive");
        QTest::newRow("v2.4") << QStringLiteral("Successfully created the remote directory Documents/New on OneDrive");
    }

    void createRemoteDirectory()
    {
        QFETCH(QString, line);
        const auto ev = parseLine(line);
        QCOMPARE(ev.kind, EventKind::CreateRemoteDir);
        QCOMPARE(ev.fileName, QStringLiteral("Documents/New"));
    }

    void rename()
    {
        const auto ev = parseLine(QStringLiteral("Moving a.txt to b.txt"));
        QCOMPARE(ev.kind, EventKind::Rename);
        QCOMPARE(ev.fileName, QStringLiteral("a.txt --> b.txt"));
    }

    void deleteItem_data()
    {
        QTest::addColumn<QString>("line");
        QTest::addColumn<QString>("file");
        QTest::newRow("v2.5 online") << QStringLiteral("Deleting item from Microsoft OneDrive: Documents/old.txt")
                                     << QStringLiteral("Documents/old.txt");
        QTest::newRow("v2.5 online file") << QStringLiteral("Deleting online file from Microsoft OneDrive: ./Documents/old.txt")
                                          << QStringLiteral("Documents/old.txt");
        QTest::newRow("v2.5 local file") << QStringLiteral("Deleting local file: Documents/old.txt")
                                         << QStringLiteral("Documents/old.txt");
        QTest::newRow("v2.5 local dir") << QStringLiteral("Deleting local directory: Documents/Old")
                                        << QStringLiteral("Documents/Old");
        QTest::newRow("v2.5 recycle bin")
            << QStringLiteral("Moving this local file to the configured 'Recycle Bin': Documents/old.txt")
            << QStringLiteral("Documents/old.txt");
        QTest::newRow("v2.4 local") << QStringLiteral("Deleting item Documents/old.txt") << QStringLiteral("Documents/old.txt");
        QTest::newRow("v2.4 remote") << QStringLiteral("Deleting item from OneDrive: Documents/old.txt")
                                     << QStringLiteral("Documents/old.txt");
    }

    void deleteItem()
    {
        QFETCH(QString, line);
        QFETCH(QString, file);
        const auto ev = parseLine(line);
        QCOMPARE(ev.kind, EventKind::Delete);
        QCOMPARE(ev.fileName, file);
    }

    void unrelatedDeletingLine()
    {
        QCOMPARE(parseLine(QStringLiteral("Deleting the saved application sync status ...")).kind, EventKind::None);
    }

    void transfer_data()
    {
        QTest::addColumn<QString>("line");
        QTest::addColumn<int>("kind");
        QTest::addColumn<QString>("file");
        QTest::addColumn<bool>("failed");
        const int up = int(EventKind::Upload);
        const int down = int(EventKind::Download);
        QTest::newRow("v2.5 upload new") << QStringLiteral("Uploading new file: Documents/report.pdf ... done")
                                         << up << QStringLiteral("Documents/report.pdf") << false;
        QTest::newRow("v2.5 upload modified") << QStringLiteral("Uploading modified file: My Docs/a b.txt ... done")
                                              << up << QStringLiteral("My Docs/a b.txt") << false;
        QTest::newRow("v2.5 upload failed") << QStringLiteral("Uploading new file: Documents/report.pdf ... failed!")
                                            << up << QStringLiteral("Documents/report.pdf") << true;
        QTest::newRow("v2.5 download") << QStringLiteral("Downloading file: Pictures/cat.jpg ... done")
                                       << down << QStringLiteral("Pictures/cat.jpg") << false;
        QTest::newRow("v2.5 download failed") << QStringLiteral("Downloading file: Pictures/cat.jpg ... failed!")
                                              << down << QStringLiteral("Pictures/cat.jpg") << true;
        QTest::newRow("v2.4 upload") << QStringLiteral("Uploading new file Documents/report.pdf ... done.")
                                     << up << QStringLiteral("Documents/report.pdf") << false;
        QTest::newRow("v2.4 download") << QStringLiteral("Downloading file Pictures/cat.jpg ... done")
                                       << down << QStringLiteral("Pictures/cat.jpg") << false;
        QTest::newRow("v2.4 split line") << QStringLiteral("Downloading file Pictures/cat.jpg ... ")
                                         << down << QStringLiteral("Pictures/cat.jpg") << false;
    }

    void transfer()
    {
        QFETCH(QString, line);
        QFETCH(int, kind);
        QFETCH(QString, file);
        QFETCH(bool, failed);
        const auto ev = parseLine(line);
        QCOMPARE(int(ev.kind), kind);
        QCOMPARE(ev.fileName, file);
        QCOMPARE(ev.failed, failed);
        QVERIFY(!ev.completesSync);
    }

    void uploadProgressIsIgnored()
    {
        QCOMPARE(parseLine(QStringLiteral("Uploading: big.iso ... 10% | ETA 00:01:00")).kind, EventKind::None);
    }
};

QTEST_GUILESS_MAIN(TestOutputParser)
#include "tst_outputparser.moc"
