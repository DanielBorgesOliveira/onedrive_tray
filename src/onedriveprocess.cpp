#include "onedriveprocess.h"

#include <QDebug>

namespace {
constexpr int kStopTimeoutMs = 5000;
constexpr int kShutdownTimeoutMs = 2000;
}  // namespace

OnedriveProcess::OnedriveProcess(const QString &program, const QStringList &arguments, QObject *parent)
    : QObject(parent)
{
    qRegisterMetaType<OutputParser::Event>();  // For queued connections and QSignalSpy (Qt 5)
    m_process.setProgram(program);
    m_process.setArguments(arguments);

    m_killTimer.setSingleShot(true);
    m_killTimer.setInterval(kStopTimeoutMs);
    connect(&m_killTimer, &QTimer::timeout, this, [this] {
        qWarning() << "onedrive did not stop in time, killing it";
        m_process.kill();
    });

    connect(&m_process, &QProcess::readyReadStandardOutput, this, &OnedriveProcess::readStandardOutput);
    connect(&m_process, &QProcess::readyReadStandardError, this, [this] {
        const QString text = QString::fromLocal8Bit(m_process.readAllStandardError()).trimmed();
        if (!text.isEmpty())
            emit errorOutput(text);
    });
    connect(&m_process, qOverload<int, QProcess::ExitStatus>(&QProcess::finished), this, &OnedriveProcess::onFinished);
    connect(&m_process, &QProcess::errorOccurred, this, &OnedriveProcess::onErrorOccurred);
}

OnedriveProcess::~OnedriveProcess()
{
    // Application shutdown: nobody is listening any more, stop the client synchronously.
    m_process.disconnect(this);
    if (m_process.state() != QProcess::NotRunning) {
        m_process.terminate();
        if (!m_process.waitForFinished(kShutdownTimeoutMs)) {
            m_process.kill();
            m_process.waitForFinished(kShutdownTimeoutMs);
        }
    }
}

void OnedriveProcess::start()
{
    if (m_process.state() != QProcess::NotRunning)
        return;
    qDebug() << "Starting" << m_process.program() << m_process.arguments();
    m_stopRequested = false;
    m_stdoutBuffer.clear();
    m_process.start();
}

void OnedriveProcess::stop()
{
    if (m_process.state() == QProcess::NotRunning) {
        emit stopped();
        return;
    }
    m_stopRequested = true;
    m_process.terminate();
    m_killTimer.start();
}

bool OnedriveProcess::isRunning() const
{
    return m_process.state() != QProcess::NotRunning;
}

qint64 OnedriveProcess::pid() const
{
    return m_process.processId();
}

void OnedriveProcess::readStandardOutput()
{
    emit outputReceived();
    m_stdoutBuffer += m_process.readAllStandardOutput();
    processBufferedLines(false);
}

void OnedriveProcess::processBufferedLines(bool flushPartialLine)
{
    // Only handle complete lines; keep any trailing partial line for later.
    int end = m_stdoutBuffer.lastIndexOf('\n');
    if (flushPartialLine)
        end = m_stdoutBuffer.size();
    if (end < 0)
        return;

    const QString chunk = QString::fromLocal8Bit(m_stdoutBuffer.left(end));
    m_stdoutBuffer.remove(0, qMin(end + 1, m_stdoutBuffer.size()));

    const QStringList lines = chunk.split(QLatin1Char('\n'), Qt::SkipEmptyParts);
    for (const QString &line : lines)
        emit eventParsed(OutputParser::parseLine(line));
}

void OnedriveProcess::onFinished(int exitCode, QProcess::ExitStatus exitStatus)
{
    m_killTimer.stop();
    processBufferedLines(true);

    if (m_stopRequested) {
        m_stopRequested = false;
        emit stopped();
    } else if (exitStatus == QProcess::CrashExit) {
        emit exitedUnexpectedly(tr("OneDrive crashed."));
    } else {
        emit exitedUnexpectedly(tr("OneDrive exited with code %1.").arg(exitCode));
    }
}

void OnedriveProcess::onErrorOccurred(QProcess::ProcessError error)
{
    // A crash is reported by finished() as well; only a failed start needs handling here.
    if (error == QProcess::FailedToStart)
        emit exitedUnexpectedly(m_process.program() + QLatin1String(": ") + m_process.errorString());
}
