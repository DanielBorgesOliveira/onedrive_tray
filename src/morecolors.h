#pragma once

#include <QDialog>

class QColorDialog;
class QToolButton;

// Dialog box to choose a custom color for the tray icon, with a live preview.
class MoreColorsDialog : public QDialog
{
    Q_OBJECT

public:
    explicit MoreColorsDialog(const QColor &defaultColor, QWidget *parent = nullptr);

    [[nodiscard]] QColor colorValidated() const;

private:
    void currentColorChanged(const QColor &color);

    QColorDialog *m_colorDlg = nullptr;
    QToolButton *m_iconButton = nullptr;
};
