#include "about_app_dialog.hpp"

#include <QApplication>
#include <QButtonGroup>
#include <QClipboard>
#include <QHeaderView>
#include <QLabel>
#include <QMenu>
#include <QMessageBox>
#include <QPushButton>
#include <QShortcut>
#include <QTableWidget>
#include <QVBoxLayout>
#include <algorithm>

#include "core/settings/app_settings.hpp"
#include "ui/primitives/line.hpp"

using namespace Qt::StringLiterals;
using namespace kisel;

AboutAppDialog::AboutAppDialog(QWidget* parent)
    : QDialog(parent)
{
    setWindowTitle(tr("About the program"));
    setAttribute(Qt::WA_DeleteOnClose);
    setWindowModality(Qt::ApplicationModal);

    auto* layout = new QVBoxLayout(this);

    auto* aboutAppWidget = new QWidget(this);
    layout->addWidget(aboutAppWidget);

    auto* aboutAppLayout = new QHBoxLayout(aboutAppWidget);

    auto* logoLabel = new QLabel(this);
    logoLabel->setFixedSize(64, 64);
    logoLabel->setPixmap(QPixmap(":/icons/kisel.svg"_L1).scaled(64, 64, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    aboutAppLayout->addWidget(logoLabel);

    auto* aboutAppInfoWidget = new QWidget(this);
    auto* aboutAppInfoLayout = new QVBoxLayout(aboutAppInfoWidget);
    aboutAppLayout->addWidget(aboutAppInfoWidget, Qt::AlignLeft);

    const QString flatpakString = APP_SETTINGS->isFlatpak() ? "(Flatpak)"_L1 : ""_L1;
    auto* nameLabel = new QLabel(tr("<b>Kisel %1 %2 ©%3</b>").arg(APP_VERSION, flatpakString, APP_AUTHOR), this);
    aboutAppInfoLayout->addWidget(nameLabel);

    auto* descriptionLabel = new QLabel(tr("<i>Efficient launch of Windows programs</i>"), this);
    aboutAppInfoLayout->addWidget(descriptionLabel);

    auto* sourceCodeLabel = new QLabel(tr("<a href='%1'>Source code (%2)</a>").arg("https://github.com/seinedkoda/kisel", "GNU GPLv3"), this);
    sourceCodeLabel->setOpenExternalLinks(true);
    aboutAppInfoLayout->addWidget(sourceCodeLabel);

    layout->addWidget(new Line(this));

    auto* detailInfoWidget = new QWidget(this);
    layout->addWidget(detailInfoWidget);

    auto* detailInfoLayout = new QVBoxLayout(detailInfoWidget);
    detailInfoLayout->setContentsMargins(0, 0, 0, 0);
    detailInfoLayout->setAlignment(Qt::AlignHCenter);

    auto* systemInfoLabel = new QLabel(tr("<b>System Information:</b>"), this);
    detailInfoLayout->addWidget(systemInfoLabel);

    auto* systemInfoWidget = new QTableWidget(this);
    systemInfoWidget->setColumnCount(2);
    systemInfoWidget->horizontalHeader()->setVisible(false);
    systemInfoWidget->verticalHeader()->setVisible(false);
    systemInfoWidget->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    systemInfoWidget->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    systemInfoWidget->setSelectionMode(QAbstractItemView::ExtendedSelection);
    systemInfoWidget->setEditTriggers(QAbstractItemView::NoEditTriggers);
    addCopyAction(systemInfoWidget);
    detailInfoLayout->addWidget(systemInfoWidget);

    const QString supportedVulkanVersion = AppSettings::deviceSupportsVulkan() ? AppSettings::vulkanApiVersion().toString() : tr("Unavailable");

    addRowItem(systemInfoWidget, tr("OS"), QSysInfo::prettyProductName());
    addRowItem(systemInfoWidget, tr("Supported Vulkan API"), supportedVulkanVersion);
    fitTableHeight(systemInfoWidget);

    auto* componentsLabel = new QLabel(tr("<b>Third-party components:</b>"), this);
    detailInfoLayout->addWidget(componentsLabel);

    auto* componentsWidget = new QTableWidget(this);
    componentsWidget->setColumnCount(2);
    componentsWidget->horizontalHeader()->setVisible(false);
    componentsWidget->verticalHeader()->setVisible(false);
    componentsWidget->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    componentsWidget->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    componentsWidget->setSelectionMode(QAbstractItemView::ExtendedSelection);
    componentsWidget->setEditTriggers(QAbstractItemView::NoEditTriggers);
    addCopyAction(componentsWidget);
    detailInfoLayout->addWidget(componentsWidget);

    addRowItem(componentsWidget, "umu-run"_L1, APP_SETTINGS->umuPath());
    addRowItem(componentsWidget, "wine"_L1, AppSettings::systemWinePath());
    addRowItem(componentsWidget, "winetricks"_L1, AppSettings::winetricksPath());
    addRowItem(componentsWidget, "mangohud"_L1, AppSettings::mangoHudPath());
    addRowItem(componentsWidget, "obs-vkcapture"_L1, AppSettings::obsVkCapturePath());
    addRowItem(componentsWidget, "gamescope"_L1, AppSettings::gamescopePath());
    fitTableHeight(componentsWidget);

    auto* aboutQtButton = new QPushButton(tr("About Qt"), this);
    connect(aboutQtButton, &QPushButton::clicked, this, [this] { QMessageBox::aboutQt(this, tr("About Qt")); });

    auto* buttonBox = new QDialogButtonBox(QDialogButtonBox::Ok, this);
    connect(buttonBox, &QDialogButtonBox::accepted, this, &QDialog::close);
    buttonBox->addButton(aboutQtButton, QDialogButtonBox::HelpRole);
    layout->addWidget(buttonBox);

    adjustSize();
    setFixedSize(size());
}

void AboutAppDialog::addRowItem(QTableWidget* table, const QString& name, const QString& value)
{
    int row = table->rowCount();
    table->insertRow(row);
    table->setItem(row, 0, new QTableWidgetItem(name));
    table->setItem(row, 1, new QTableWidgetItem(value));
}

void AboutAppDialog::fitTableHeight(QTableWidget* table)
{
    table->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    table->resizeRowsToContents();
    int height = table->frameWidth() * 2;
    for (int row = 0; row < table->rowCount(); ++row) {
        height += table->rowHeight(row);
    }
    table->setFixedHeight(height);
}

void AboutAppDialog::addCopyAction(QTableWidget* table)
{
    auto* copyShortcut = new QShortcut(QKeySequence::Copy, table);
    copyShortcut->setContext(Qt::WidgetShortcut);
    connect(copyShortcut, &QShortcut::activated, table, [table] {
        copySelection(table);
    });

    table->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(table, &QTableWidget::customContextMenuRequested, this, [this, table](const QPoint& pos) {
        QMenu menu;
        QAction* copy = menu.addAction(QIcon::fromTheme("edit-copy"), tr("Copy"));
        connect(copy, &QAction::triggered, table, [table] {
            copySelection(table);
        });
        menu.exec(table->viewport()->mapToGlobal(pos));
    });
}

void AboutAppDialog::copySelection(QTableWidget* table)
{
    auto indexes = table->selectionModel()->selectedIndexes();
    if (indexes.isEmpty()) {
        return;
    }

    std::ranges::sort(indexes, [](const QModelIndex& a, const QModelIndex& b) {
        return a.row() != b.row() ? a.row() < b.row() : a.column() < b.column();
    });

    QStringList lines;
    int currentRow = indexes.first().row();
    QStringList cells;
    for (const QModelIndex& index : std::as_const(indexes)) {
        if (index.row() != currentRow) {
            lines << cells.join("\t"_L1);
            cells.clear();
            currentRow = index.row();
        }
        cells << index.data().toString();
    }
    lines << cells.join("\t"_L1);

    QApplication::clipboard()->setText(lines.join("\n"_L1));
}
