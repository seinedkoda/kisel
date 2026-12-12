#include "edit_shortcut_dialog.hpp"

#include <QVBoxLayout>
#include <QLabel>
#include <QDialogButtonBox>

#include "ui/primitives/line.hpp"

using namespace Qt::StringLiterals;
using namespace kisel;

EditShortcutDialog::EditShortcutDialog(Shortcut* shortcut, QWidget* parent)
    : QDialog(parent)
    , m_shortcut(shortcut)
    , m_editWidget(new EditShortcutWidget(m_shortcut, this))
{
    setWindowTitle(tr("Edit shortcut"));
    setAttribute(Qt::WA_DeleteOnClose);
    setWindowModality(Qt::ApplicationModal);

    auto* layout = new QVBoxLayout(this);
    layout->setAlignment(Qt::AlignTop);

    auto* titleLabel = new QLabel(tr("<h3>Edit shortcut</h3>"));
    layout->addWidget(titleLabel);

    layout->addWidget(m_editWidget);

    layout->addWidget(new Line(this));

    layout->addStretch();

    auto* buttonBox = new QDialogButtonBox(this);
    layout->addWidget(buttonBox);
    buttonBox->setStandardButtons(QDialogButtonBox::Save | QDialogButtonBox::Cancel);
    connect(buttonBox, &QDialogButtonBox::rejected, this, &QDialog::close);
    connect(buttonBox, &QDialogButtonBox::accepted, this, &QDialog::accept);
}

void EditShortcutDialog::accept()
{
    m_editWidget->apply();
    m_shortcut->save();
    QDialog::accept();
}
