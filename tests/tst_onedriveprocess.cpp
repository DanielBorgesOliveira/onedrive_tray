#include "onedriveprocess.h"

#include <QSignalSpy>
#include <QtTest>

using OutputParser::EventKind;

namespace {
QStringList shell(const QString &script)
{
    return {QStringLiteral("-c"), script};
}
}  // namespace

class TestOnedriveProcess : public QObject
{
    Q_OBJECT

private slots:
    void parsesOutputAndReportsUnexpectedExit()
    {
        OnedriveProcess process(QStringLiteral("/bin/sh"),
                                shell(QStringLiteral("echo 'Downloading file: a.txt ... done'; "
                                                     "printf 'Sync with Microsoft OneDrive is complete'; exit 3")));
        QSignalSpy events(&process, &OnedriveProcess::eventParsed);
        QSignalSpy exited(&process, &OnedriveProcess::exitedUnexpectedly);
        QSignalSpy stopped(&process, &OnedriveProcess::stopped);

        process.start();
        QVERIFY(exited.wait(5000));

        // The last line has no trailing newline and must still be parsed.
        QCOMPARE(events.count(), 2);
        const auto first = events.at(0).at(0).value<OutputParser::Event>();
        QCOMPARE(first.kind, EventKind::Download);
        QCOMPARE(first.fileName, QStringLiteral("a.txt"));
        QCOMPARE(events.at(1).at(0).value<OutputParser::Event>().kind, EventKind::SyncComplete);

        QVERIFY(exited.at(0).at(0).toString().contains(QLatin1String("3")));
        QCOMPARE(stopped.count(), 0);
        QVERIFY(!process.isRunning());
    }

    void reportsFailureToStart()
    {
        OnedriveProcess process(QStringLiteral("/nonexistent/onedrive"), {});
        QSignalSpy exited(&process, &OnedriveProcess::exitedUnexpectedly);
        process.start();
        QTRY_COMPARE_WITH_TIMEOUT(exited.count(), 1, 5000);
        QVERIFY(exited.at(0).at(0).toString().startsWith(QLatin1String("/nonexistent/onedrive: ")));
    }

    void stopIsAsynchronous()
    {
        OnedriveProcess process(QStringLiteral("/bin/sh"), shell(QStringLiteral("exec sleep 30")));
        QSignalSpy stopped(&process, &OnedriveProcess::stopped);
        QSignalSpy exited(&process, &OnedriveProcess::exitedUnexpectedly);
        process.start();
        QTRY_VERIFY_WITH_TIMEOUT(process.pid() > 0, 5000);

        QElapsedTimer timer;
        timer.start();
        process.stop();
        QVERIFY(timer.elapsed() < 500);  // stop() must not block the GUI
        QVERIFY(stopped.wait(5000));
        QCOMPARE(exited.count(), 0);
        QVERIFY(!process.isRunning());
    }

    void stopKillsAClientIgnoringSigterm()
    {
        OnedriveProcess process(QStringLiteral("/bin/sh"),
                                shell(QStringLiteral("trap '' TERM; echo ready; while :; do sleep 0.1; done")));
        QSignalSpy output(&process, &OnedriveProcess::outputReceived);
        QSignalSpy stopped(&process, &OnedriveProcess::stopped);
        process.start();
        QVERIFY(output.wait(5000));
        process.stop();
        QVERIFY(stopped.wait(10000));
    }

    void stopWhenNotRunning()
    {
        OnedriveProcess process(QStringLiteral("/bin/true"), {});
        QSignalSpy stopped(&process, &OnedriveProcess::stopped);
        process.stop();
        QCOMPARE(stopped.count(), 1);
    }
};

QTEST_GUILESS_MAIN(TestOnedriveProcess)
#include "tst_onedriveprocess.moc"
