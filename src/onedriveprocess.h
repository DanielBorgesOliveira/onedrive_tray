#pragma once

#include "outputparser.h"

#include <QObject>
#include <QProcess>
#include <QStringList>
#include <QTimer>

// Runs the onedrive client, splits its output into lines and parses them.
// Stopping never blocks the GUI: the client gets SIGTERM, then SIGKILL if it
// has not exited after a timeout.
class OnedriveProcess : public QObject
{
    Q_OBJECT

public:
    OnedriveProcess(const QString &program, const QStringList &arguments, QObject *parent = nullptr);
    ~OnedriveProcess() override;

    void start();
    void stop();  // Asynchronous; emits stopped() once the client has exited

    [[nodiscard]] bool isRunning() const;
    [[nodiscard]] qint64 pid() const;
    [[nodiscard]] QString program() const { return m_process.program(); }
    [[nodiscard]] QStringList arguments() const { return m_process.arguments(); }

signals:
    void outputReceived();                              // Any standard output, before it is parsed
    void eventParsed(const OutputParser::Event &event);  // One per line of standard output
    void errorOutput(const QString &text);              // Standard error
    void stopped();                                     // Exited after stop() was called
    void exitedUnexpectedly(const QString &reason);     // Crashed, exited by itself or failed to start

private:
    void readStandardOutput();
    void processBufferedLines(bool flushPartialLine);
    void onFinished(int exitCode, QProcess::ExitStatus exitStatus);
    void onErrorOccurred(QProcess::ProcessError error);

    QProcess m_process;
    QTimer m_killTimer;
    QByteArray m_stdoutBuffer;  // Partial line not yet terminated by '\n'
    bool m_stopRequested = false;
};
