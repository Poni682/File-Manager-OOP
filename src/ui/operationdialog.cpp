#include "operationdialog.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QDialogButtonBox>
#include <QPushButton>

OperationDialog::OperationDialog(Mode mode, const QString& currentName, QWidget* parent)
    : QDialog(parent), m_mode(mode)
{
    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->setSpacing(12);
    layout->setContentsMargins(20, 20, 20, 20);

    switch (mode) {
        case Mode::CreateFile:
            setWindowTitle("Create File");
            layout->addWidget(new QLabel("File name:"));
            m_nameEdit = new QLineEdit(this);
            m_nameEdit->setPlaceholderText("e.g. document.txt");
            layout->addWidget(m_nameEdit);
            break;

        case Mode::CreateDir:
            setWindowTitle("Create Directory");
            layout->addWidget(new QLabel("Directory name:"));
            m_nameEdit = new QLineEdit(this);
            m_nameEdit->setPlaceholderText("e.g. NewFolder");
            layout->addWidget(m_nameEdit);
            break;

        case Mode::Rename:
            setWindowTitle("Rename");
            layout->addWidget(new QLabel("New name:"));
            m_nameEdit = new QLineEdit(currentName, this);
            m_nameEdit->selectAll();
            layout->addWidget(m_nameEdit);
            break;

        case Mode::MoveCopy:
            setWindowTitle("Move / Copy");
            layout->addWidget(new QLabel("Destination path:"));
            m_nameEdit = new QLineEdit(this);
            m_nameEdit->setPlaceholderText("/home/user/destination");
            layout->addWidget(m_nameEdit);

            layout->addWidget(new QLabel("Operation:"));
            m_opCombo = new QComboBox(this);
            m_opCombo->addItem("Move", false);
            m_opCombo->addItem("Copy", true);
            layout->addWidget(m_opCombo);
            break;
    }

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    layout->addWidget(buttons);

    if (m_nameEdit) m_nameEdit->setFocus();
    setMinimumWidth(360);
}

QString OperationDialog::name() const {
    return m_nameEdit ? m_nameEdit->text().trimmed() : QString();
}

bool OperationDialog::isCopy() const {
    if (!m_opCombo) return false;
    return m_opCombo->currentData().toBool();
}
