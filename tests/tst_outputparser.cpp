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

    void freeSpace()
    {
        const auto ev = parseLine(QStringLiteral("Remaining Free Space: 1073741824"));
        QCOMPARE(ev.kind, EventKind::FreeSpace);
        QCOMPARE(ev.freeSpace, qint64(1073741824));
        QVERIFY(ev.completesSync);
    }

    void syncComplete()
    {
        QCOMPARE(parseLine(QStringLiteral("Sync with OneDrive is complete")).kind, EventKind::SyncComplete);
        QCOMPARE(parseLine(QStringLiteral("[M] Monitored directory removed: x")).kind, EventKind::SyncComplete);
    }

    void createLocalDirectory()
    {
        const auto ev = parseLine(QStringLiteral("Creating local directory: Documents/New"));
        QCOMPARE(ev.kind, EventKind::CreateLocalDir);
        QCOMPARE(ev.fileName, QStringLiteral("Documents/New"));
    }

    void createRemoteDirectory()
    {
        const auto ev = parseLine(QStringLiteral("Successfully created the remote directory Documents/New on OneDrive"));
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
        QTest::newRow("local") << QStringLiteral("Deleting item Documents/old.txt") << QStringLiteral("Documents/old.txt");
        QTest::newRow("remote") << QStringLiteral("Deleting item from OneDrive: Documents/old.txt")
                                << QStringLiteral("Documents/old.txt");
    }

    void deleteItem()
    {
        QFETCH(QString, line);
        QFETCH(QString, file);
        const auto ev = parseLine(line);
        QCOMPARE(ev.kind, EventKind::Delete);
        QCOMPARE(ev.fileName, file);
        QVERIFY(ev.completesSync);
    }

    void upload()
    {
        const auto ev = parseLine(QStringLiteral("Uploading new file Documents/report.pdf ... done."));
        QCOMPARE(ev.kind, EventKind::Upload);
        QCOMPARE(ev.fileName, QStringLiteral("Documents/report.pdf"));
        QVERIFY(!ev.completesSync);
    }

    void download()
    {
        const auto ev = parseLine(QStringLiteral("Downloading file Pictures/cat.jpg ... done"));
        QCOMPARE(ev.kind, EventKind::Download);
        QCOMPARE(ev.fileName, QStringLiteral("Pictures/cat.jpg"));
    }
};

QTEST_GUILESS_MAIN(TestOutputParser)
#include "tst_outputparser.moc"
