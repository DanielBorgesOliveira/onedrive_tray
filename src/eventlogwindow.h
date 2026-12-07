#pragma once

#include <QDialog>

class QCloseEvent;
class QPlainTextEdit;

// The "Recent events" window: a timestamped log of what the onedrive client did.
// Closing it only hides it; hidden() is emitted so its geometry can be saved.
class EventLogWindow : public QDialog
{
    Q_OBJECT

public:
    explicit EventLogWindow(QWidget *parent = nullptr);

    void addInfo(const QString &info);
    void addError(const QString &error);
    void addOperation(const QString &operation, const QString &fileName, bool failed = false);

signals:
    void hidden();

protected:
    void closeEvent(QCloseEvent *event) override;

private:
    void append(const QString &html);

    QPlainTextEdit *m_events = nullptr;
};
