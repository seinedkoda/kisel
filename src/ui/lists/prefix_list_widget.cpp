#include "prefix_list_widget.hpp"

#include <QDesktopServices>
#include <QInputDialog>
#include <QMenu>
#include <QMessageBox>
#include <QPushButton>
#include <QVBoxLayout>

#include "core/appsystem/app_system.hpp"
#include "core/settings/app_settings.hpp"
#include "ui/dialogs/prefixes/create_prefix_dialog.hpp"
#include "ui/dialogs/prefixes/prefix_components_dialog.hpp"
#include "ui/dialogs/settings/prefix_settings_dialog.hpp"

using namespace kisel;

PrefixListWidget::PrefixListWidget(QWidget* parent)
    : QWidget(parent)
    , m_prefixListView(new QListView(this))
{
    auto* layout = new QVBoxLayout(this);

    m_prefixListView->setModel(PREFIX_MODEL);
    m_prefixListView->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(m_prefixListView, &QListView::customContextMenuRequested, this, &PrefixListWidget::onContextMenuRequested);
    layout->addWidget(m_prefixListView);

    auto* createPrefixButton = new QPushButton(QIcon::fromTheme("list-add"), tr("Create new"), this);
    connect(createPrefixButton, &QPushButton::clicked, this, [this] {
        auto* dialog = new CreatePrefixDialog(this);
        dialog->exec();
        dialog->deleteLater();
    });
    layout->addWidget(createPrefixButton);
}

void PrefixListWidget::onContextMenuRequested(const QPoint& pos)
{
    QModelIndex index = m_prefixListView->indexAt(pos);

    if (!index.isValid()) {
        return;
    }

    Prefix* prefix = PREFIX_MODEL->prefixAtRow(index.row());
    if (prefix == nullptr) {
        return;
    }
    const QString prefixPath = prefix->path();
    const QString prefixName = prefix->name();
    const QPersistentModelIndex persistentIndex(index);

    QMenu menu(this);

    QAction* renameAction = menu.addAction(QIcon::fromTheme("edit"), tr("Rename"));
    connect(renameAction, &QAction::triggered, this, [this, persistentIndex, prefixName] {
        const QModelIndex currentIndex(persistentIndex);
        if (!currentIndex.isValid()) {
            return;
        }
        bool ok = false;
        QString newName = QInputDialog::getText(this,
            tr("Rename prefix"), tr("New name:"),
            QLineEdit::Normal,
            prefixName, &ok);
        if (ok) {
            PREFIX_MODEL->renamePrefix(currentIndex, newName);
        }
    });

    QAction* settingsAction = menu.addAction(QIcon::fromTheme("configure"), tr("Configure"));
    connect(settingsAction, &QAction::triggered, this, [this, prefixPath] {
        Prefix configuredPrefix(prefixPath);
        auto* prefixSettingsDialog = new PrefixSettingsDialog(configuredPrefix, this);
        prefixSettingsDialog->exec();
    });

    QMenu* toolsMenu = menu.addMenu(QIcon::fromTheme("tools"), tr("Tools"));

    QAction* componentsAction = toolsMenu->addAction(QIcon::fromTheme("plugins"), tr("Install components"));
    connect(componentsAction, &QAction::triggered, this, [this, prefixPath] {
        if (APP_SETTINGS->winetricksPath().isEmpty()) {
            QMessageBox::critical(this, tr("Opening error"), tr("\"winetricks\" not found! Please install this package to open this window"));
            return;
        }

        auto* prefixComponentsDialog = new PrefixComponentsDialog(prefixPath, this);
        prefixComponentsDialog->exec();
    });

    QAction* winecfgAction = toolsMenu->addAction(QIcon::fromTheme("wine-symbolic"), tr("Wine settings"));
    connect(winecfgAction, &QAction::triggered, this, [prefixPath] { RUN_MANAGER->startWineCfg(prefixPath); });

    QAction* explorerAction = toolsMenu->addAction(QIcon::fromTheme("document-open-folder"), tr("Explorer"));
    connect(explorerAction, &QAction::triggered, this, [prefixPath] { RUN_MANAGER->startExplorer(prefixPath); });

    QAction* regeditAction = toolsMenu->addAction(QIcon::fromTheme("view-list-text"), tr("Registry"));
    connect(regeditAction, &QAction::triggered, this, [prefixPath] { RUN_MANAGER->startRegedit(prefixPath); });

    QAction* uninstallerAction = toolsMenu->addAction(QIcon::fromTheme("entry-delete"), tr("Remove programs"));
    connect(uninstallerAction, &QAction::triggered, this, [prefixPath] { RUN_MANAGER->startUninstaller(prefixPath); });

    QAction* openAction = menu.addAction(QIcon::fromTheme("document-open-folder"), tr("Open in files"));
    connect(openAction, &QAction::triggered, this, [prefixPath] { QDesktopServices::openUrl(QUrl::fromLocalFile(prefixPath)); });

    menu.addSeparator();

    QAction* removeAction = menu.addAction(QIcon::fromTheme("entry-delete"), tr("Delete"));
    connect(removeAction, &QAction::triggered, this, [this, persistentIndex, prefixName] {
        const QModelIndex currentIndex(persistentIndex);
        if (!currentIndex.isValid()) {
            return;
        }
        if (QMessageBox::question(this, tr("Confirm"), tr("Remove the \"%1\" prefix?").arg(prefixName)) == QMessageBox::Yes) {
            PREFIX_MODEL->removeRow(currentIndex.row());
        }
    });

    menu.exec(QCursor::pos());
}
