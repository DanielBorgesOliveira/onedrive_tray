#include "eventlogwindow.h"

#include <QCloseEvent>
#include <QDateTime>
#include <QGroupBox>
#include <QLocale>
#include <QPlainTextEdit>
#include <QVBoxLayout>

namespace {

constexpr int kMaxEvents = 5000;

QString timestamp()
{
    return QDateTime::currentDateTime().toString(QLocale::system().dateTimeFormat(QLocale::ShortFormat));
}

}  // namespace

EventLogWindow::EventLogWindow(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(tr("Recent events"));

    m_events = new QPlainTextEdit;
    m_events->setReadOnly(true);
    m_events->setMaximumBlockCount(kMaxEvents);

    auto *groupLayout = new QVBoxLayout;
    groupLayout->addWidget(m_events);

    auto *groupBox = new QGroupBox(tr("Recent events"));
    groupBox->setLayout(groupLayout);

    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->addWidget(groupBox);
}

void EventLogWindow::closeEvent(QCloseEvent *event)
{
    hide();
    event->ignore();
    emit hidden();
}

void EventLogWindow::append(const QString &html)
{
    m_events->appendHtml(QLatin1String("<p><span style=\"color:gray;\">") + timestamp() + QLatin1String(" </span>")
                         + html + QLatin1String("</p>"));
}

void EventLogWindow::addInfo(const QString &info)
{
    append(QLatin1String("<span> ") + info.toHtmlEscaped() + QLatin1String("</span>"));
}

void EventLogWindow::addError(const QString &error)
{
    if (error.isEmpty())
        return;
    append(QLatin1String("<span style=\"color:red;\"> ") + error.toHtmlEscaped() + QLatin1String("</span>"));
}

void EventLogWindow::addOperation(const QString &operation, const QString &fileName, bool failed)
{
    const QLatin1String color = failed ? QLatin1String("red") : QLatin1String("#3b7dd8");
    QString html = QLatin1String("<span style=\"color:") + color + QLatin1String(";\"> ") + operation.toHtmlEscaped()
                   + QLatin1String(", <b>") + fileName.toHtmlEscaped() + QLatin1String("</b>");
    if (failed)
        html += QLatin1String(" (") + tr("failed").toHtmlEscaped() + QLatin1Char(')');
    append(html + QLatin1String(" </span>"));
}
