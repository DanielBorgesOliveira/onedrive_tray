#include "morecolors.h"

#include "iconinfo.h"

#include <QBoxLayout>
#include <QColorDialog>
#include <QDialogButtonBox>
#include <QGroupBox>
#include <QToolButton>

MoreColorsDialog::MoreColorsDialog(const QColor &defaultColor, QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(tr("More colors"));

    m_colorDlg = new QColorDialog(this);
    m_colorDlg->setWindowFlags(Qt::Widget);
    m_colorDlg->setWindowTitle(tr("Icon color"));
    m_colorDlg->setOptions(QColorDialog::DontUseNativeDialog | QColorDialog::NoButtons);
    m_colorDlg->setCurrentColor(defaultColor);

    const QColor customColors[] = {Qt::blue, Qt::black, Qt::white, Qt::green, Qt::red, Qt::yellow, Qt::cyan};
    int index = 0;
    for (const QColor &c : customColors)
        QColorDialog::setCustomColor(index++, c);

    connect(m_colorDlg, &QColorDialog::currentColorChanged, this, &MoreColorsDialog::currentColorChanged);

    m_iconButton = new QToolButton;
    m_iconButton->setIconSize(QSize(128, 128));
    m_iconButton->setIcon(IconInfo::changeColorIcon(IconInfo::syncingOnedriveIconPathName(), defaultColor));

    auto *hLayout = new QHBoxLayout;
    hLayout->addWidget(m_colorDlg);
    hLayout->addWidget(m_iconButton);
    auto *groupBox = new QGroupBox(tr("Color your clouds..."));
    groupBox->setLayout(hLayout);

    auto *buttonBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    connect(buttonBox, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttonBox, &QDialogButtonBox::rejected, this, &QDialog::reject);

    auto *vLayout = new QVBoxLayout(this);
    vLayout->addWidget(groupBox);
    vLayout->addWidget(buttonBox);
    vLayout->setSizeConstraint(QLayout::SetFixedSize);  // Prevent resizing the window
}

void MoreColorsDialog::currentColorChanged(const QColor &color)
{
    m_iconButton->setIcon(IconInfo::changeColorIcon(IconInfo::syncingOnedriveIconPathName(), color));
}

QColor MoreColorsDialog::colorValidated() const
{
    return m_colorDlg->currentColor();
}
