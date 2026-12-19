#include "prefix_list_dialog.hpp"

#include <QLabel>
#include <QVBoxLayout>

#include "ui/lists/prefix_list_widget.hpp"

using namespace kisel;

PrefixListDialog::PrefixListDialog(QWidget* parent)
    : QDialog(parent)
{
    setWindowTitle(tr("Prefixes"));
    setAttribute(Qt::WA_DeleteOnClose);
    setMinimumWidth(400);

    auto* layout = new QVBoxLayout(this);

    auto* listLabel = new QLabel(tr("<h3>Prefixes</h3>"), this);
    layout->addWidget(listLabel);

    auto* prefixListWidget = new PrefixListWidget(this);
    prefixListWidget->layout()->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(prefixListWidget);
}
