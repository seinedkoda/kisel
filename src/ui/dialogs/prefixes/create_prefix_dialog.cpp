#include "create_prefix_dialog.hpp"

#include <QDialogButtonBox>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

#include "core/appsystem/app_system.hpp"

using namespace kisel;

CreatePrefixDialog::CreatePrefixDialog(QWidget* parent)
    : QDialog(parent)
    , m_createdPrefix(nullptr)
    , m_nameInput(new QLineEdit(this))
    , m_saveButton(new QPushButton(QIcon::fromTheme("document-save"), tr("Save"), this))
{
    setWindowTitle(tr("Add new prefix"));
    setMinimumWidth(400);

    auto* layout = new QVBoxLayout(this);

    auto* nameLabel = new QLabel(tr("Enter the prefix name"), this);
    layout->addWidget(nameLabel);

    m_nameInput->setPlaceholderText(tr("Name"));
    layout->addWidget(m_nameInput);

    m_saveButton->setEnabled(false);

    auto* closeButton = new QPushButton(QIcon::fromTheme("window-close"), tr("Close"), this);
    connect(closeButton, &QPushButton::clicked, this, &CreatePrefixDialog::close);

    auto* buttonBox = new QDialogButtonBox(Qt::Horizontal);
    buttonBox->addButton(m_saveButton, QDialogButtonBox::AcceptRole);
    buttonBox->addButton(closeButton, QDialogButtonBox::RejectRole);
    layout->addWidget(buttonBox);

    connect(m_nameInput, &QLineEdit::textChanged, this, [this](const QString& text) {
        m_saveButton->setEnabled(PREFIX_MODEL->isValidPrefixName(text));
    });

    connect(m_saveButton, &QPushButton::clicked, this, [this] {
        m_createdPrefix = PREFIX_MODEL->createFromName(m_nameInput->text().trimmed());
        if (m_createdPrefix != nullptr) {
            accept();
        }
    });

    adjustSize();
    setFixedSize(size());
}

Prefix* CreatePrefixDialog::createdPrefix()
{
    return m_createdPrefix;
}
