#include "shortcuts_list_widget.hpp"

#include <QDesktopServices>
#include <QFileDialog>
#include <QInputDialog>
#include <QLabel>
#include <QMenu>
#include <QMessageBox>
#include <QPushButton>
#include <QTimer>
#include <QVBoxLayout>

#include "core/appsystem/app_system.hpp"
#include "core/shortcuts/shortcut_model.hpp"
#include "core/shortcuts/shortcut_node.hpp"
#include "ui/dialogs/settings/prefix_settings_dialog.hpp"
#include "ui/dialogs/shortcuts/create_shortcuts_dialog.hpp"
#include "ui/dialogs/shortcuts/edit_shortcut_dialog.hpp"

using namespace kisel;

ShortcutsListWidget::ShortcutsListWidget(QWidget* parent)
    : QWidget(parent)
    , m_proxyModel(new QSortFilterProxyModel(this))
    , m_treeView(new QTreeView(this))
{
    setWindowTitle(tr("Shortcuts"));
    setAttribute(Qt::WA_DeleteOnClose);

    auto* layout = new QVBoxLayout(this);

    auto* listLabel = new QLabel(tr("<h3>Shortcuts</h3>"), this);
    layout->addWidget(listLabel);

    m_proxyModel->setSourceModel(SHORTCUT_MODEL);
    m_proxyModel->setRecursiveFilteringEnabled(true);
    m_proxyModel->setFilterCaseSensitivity(Qt::CaseInsensitive);
    m_proxyModel->setFilterKeyColumn(0);
    m_proxyModel->setSortCaseSensitivity(Qt::CaseInsensitive);

    auto* filterEdit = new QLineEdit(this);
    layout->addWidget(filterEdit);
    filterEdit->setPlaceholderText(tr("Search..."));
    filterEdit->setClearButtonEnabled(true);

    auto* debounce = new QTimer(this);
    debounce->setSingleShot(true);
    debounce->setInterval(150);
    connect(filterEdit, &QLineEdit::textChanged, debounce, [debounce] { debounce->start(); });
    connect(debounce, &QTimer::timeout, this, [this, filterEdit] {
        m_proxyModel->setFilterFixedString(filterEdit->text().trimmed());
        if (!filterEdit->text().isEmpty()) {
            m_treeView->expandAll();
        }
    });

    layout->addWidget(m_treeView);
    m_treeView->setModel(m_proxyModel);
    m_treeView->setHeaderHidden(true);
    m_treeView->setUniformRowHeights(true);
    m_treeView->setAnimated(true);
    m_treeView->setSelectionMode(QAbstractItemView::ExtendedSelection);
    m_treeView->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_treeView->setDragEnabled(true);
    m_treeView->setDragDropMode(QAbstractItemView::InternalMove);
    m_treeView->setAcceptDrops(true);
    m_treeView->setDropIndicatorShown(true);

    m_treeView->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(m_treeView, &QTreeView::customContextMenuRequested, this, &ShortcutsListWidget::onContextMenuRequest);

    auto* createShortcutButton = new QPushButton(QIcon::fromTheme("list-add"), tr("Create shortcut"), this);
    connect(createShortcutButton, &QPushButton::clicked, this, [this] {
        showCreateShortcutDialog(this);
    });
    layout->addWidget(createShortcutButton);
}

void ShortcutsListWidget::onContextMenuRequest(const QPoint& pos)
{
    const QModelIndexList selectedIndexes = m_proxyModel->mapSelectionToSource(m_treeView->selectionModel()->selection()).indexes();
    const QModelIndex index = m_proxyModel->mapToSource(m_treeView->indexAt(pos));
    if (!index.isValid()) {
        return;
    }

    QMenu* menu = createContextMenu(this, selectedIndexes, index);
    menu->exec(QCursor::pos());
    menu->deleteLater();
}

QMenu* ShortcutsListWidget::createContextMenu(QWidget* parent, const QModelIndexList& indexes, const QModelIndex& currentIndex)
{
    auto* menu = new QMenu(parent);

    const ShortcutNode* node = SHORTCUT_MODEL->node(currentIndex);

    if (indexes.isEmpty() || node == nullptr) {
        QAction* refreshAction = menu->addAction(QIcon::fromTheme("view-refresh"), tr("Refresh"));
        connect(refreshAction, &QAction::triggered, parent, [] { SHORTCUT_MODEL->reload(); });
        return menu;
    }

    const ShortcutNode::Type type = node->type();

    addEditAction(menu, currentIndex, node);
    addPrefixSettingsAction(menu, currentIndex, node);
    addCreateMenu(menu, currentIndex, type);
    addOpenAction(menu, currentIndex);
    addDeleteAction(menu, indexes, type);

    return menu;
}

void ShortcutsListWidget::addEditAction(QMenu* menu, const QModelIndex& index, const ShortcutNode* node)
{
    if (node == nullptr || !node->isEditable()) {
        return;
    }

    QAction* editAction = menu->addAction(QIcon::fromTheme("edit"), tr("Edit"));
    const QPersistentModelIndex persistentIndex(index);
    connect(editAction, &QAction::triggered, menu, [menu, persistentIndex] {
        const QModelIndex currentIndex(persistentIndex);
        ShortcutNode* currentNode = SHORTCUT_MODEL->node(currentIndex);
        if (currentNode == nullptr) {
            return;
        }

        if (currentNode->type() == ShortcutNode::Type::Shortcut) {
            auto* editShortcutDialog = new EditShortcutDialog(currentNode->shortcut(), menu);
            if (editShortcutDialog->exec() == QDialog::Accepted) {
                emit SHORTCUT_MODEL->dataChanged(currentIndex, currentIndex, { Qt::DisplayRole, Qt::DecorationRole });
            }
        } else {
            bool ok = false;
            QString newName = QInputDialog::getText(menu, tr("Rename folder"), tr("New name:"), QLineEdit::Normal, currentNode->name(), &ok);
            if (ok) {
                SHORTCUT_MODEL->renameFolder(currentIndex, newName);
            }
        }
    });
}

void ShortcutsListWidget::addPrefixSettingsAction(QMenu* menu, const QModelIndex& index, const ShortcutNode* node)
{
    const Shortcut* shortcut = node != nullptr ? node->shortcut() : nullptr;
    if (shortcut != nullptr) {
        const QString prefixPath = shortcut->prefixPath();
        QAction* prefixSettingsAction = menu->addAction(QIcon::fromTheme("configure"), tr("Configure prefix"));
        connect(prefixSettingsAction, &QAction::triggered, menu, [menu, prefixPath] {
            Prefix prefix(prefixPath);
            auto* prefixSettingsDialog = new PrefixSettingsDialog(prefix, menu->window());
            prefixSettingsDialog->exec();
        });
    }
}

void ShortcutsListWidget::addCreateMenu(QMenu* menu, const QModelIndex& index, ShortcutNode::Type type)
{
    if (type == ShortcutNode::Type::Shortcut) {
        return;
    }

    QMenu* createMenu = menu->addMenu(QIcon::fromTheme("list-add"), tr("Create "));
    const QPersistentModelIndex persistentIndex(index);

    if (type == ShortcutNode::Type::Folder || type == ShortcutNode::Type::Library) {
        QAction* createFolderAction = createMenu->addAction(tr("Folder..."));
        connect(createFolderAction, &QAction::triggered, menu, [menu, persistentIndex] {
            const QModelIndex currentIndex(persistentIndex);
            if (!currentIndex.isValid()) {
                return;
            }
            bool ok = false;
            QString name = QInputDialog::getText(menu, tr("New folder"), tr("Name:"), QLineEdit::Normal, QString(), &ok);
            if (ok) {
                SHORTCUT_MODEL->createFolder(currentIndex, name);
            }
        });
    }

    QAction* createShortcutAction = createMenu->addAction(tr("Shortcut..."));
    connect(createShortcutAction, &QAction::triggered, menu, [menu, persistentIndex] {
        const QModelIndex currentIndex(persistentIndex);
        if (currentIndex.isValid()) {
            showCreateShortcutDialog(menu->window(), currentIndex);
        }
    });
}

void ShortcutsListWidget::showCreateShortcutDialog(QWidget* parentWidget, const QModelIndex& parentIndex)
{
    QFileInfo exeFileInfo = ExecutableFile::getExecutableFileInfo(parentWidget, QDir::homePath());
    if (exeFileInfo.exists()) {
        auto* createShortcutsDialog = new CreateShortcutsDialog(exeFileInfo.absoluteFilePath(), parentIndex, parentWidget);
        createShortcutsDialog->exec();
        createShortcutsDialog->deleteLater();
    } else {
        QMessageBox::critical(parentWidget, tr("Error"), tr("An unsuitable executable file has been selected"));
    }
}

void ShortcutsListWidget::addOpenAction(QMenu* menu, const QModelIndex& index)
{
    const ShortcutNode* node = SHORTCUT_MODEL->node(index);
    if (node == nullptr) {
        return;
    }

    if (node->type() == ShortcutNode::Type::Shortcut) {
        const Shortcut* shortcut = node->shortcut();
        if (shortcut == nullptr) {
            return;
        }
        const QString shortcutFolder = QFileInfo(node->path()).path();
        const QString exeFolder = QFileInfo(shortcut->exeFilePath()).path();
        const QString prefixPath = shortcut->prefixPath();

        QMenu* shortcutOpenMenu = menu->addMenu(QIcon::fromTheme("document-open-folder"), tr("Open "));

        QAction* openShortcutAction = shortcutOpenMenu->addAction(tr("Shortcut file"));
        connect(openShortcutAction, &QAction::triggered, menu, [shortcutFolder] {
            QDesktopServices::openUrl(QUrl::fromLocalFile(shortcutFolder));
        });

        QAction* openExeFileAction = shortcutOpenMenu->addAction(tr("Executable file"));
        connect(openExeFileAction, &QAction::triggered, menu, [exeFolder] {
            QDesktopServices::openUrl(QUrl::fromLocalFile(exeFolder));
        });

        QAction* openPrefixAction = shortcutOpenMenu->addAction(tr("Prefix folder"));
        connect(openPrefixAction, &QAction::triggered, menu, [prefixPath] {
            QDesktopServices::openUrl(QUrl::fromLocalFile(prefixPath));
        });
    } else {
        const QString folderPath = node->path();
        QAction* openFolderAction = menu->addAction(QIcon::fromTheme("document-open-folder"), tr("Open "));
        connect(openFolderAction, &QAction::triggered, menu, [folderPath] {
            QDesktopServices::openUrl(QUrl::fromLocalFile(folderPath));
        });
    }
}

void ShortcutsListWidget::addDeleteAction(QMenu* menu, const QModelIndexList& indexes, ShortcutNode::Type currentType)
{
    if (currentType == ShortcutNode::Type::Shortcut || currentType == ShortcutNode::Type::Folder) {
        QList<QPersistentModelIndex> persistentIndexes;
        persistentIndexes.reserve(indexes.size());
        for (const QModelIndex& index : indexes) {
            if (index.isValid() && index.column() == 0) {
                persistentIndexes.append(QPersistentModelIndex(index));
            }
        }

        menu->addSeparator();

        QAction* deleteAction = menu->addAction(QIcon::fromTheme("entry-delete"), tr("Delete..."));
        connect(deleteAction, &QAction::triggered, menu, [menu, persistentIndexes] {
            if (QMessageBox::question(menu->window(), tr("Confirm"), tr("Delete selected items?")) == QMessageBox::Yes) {
                QModelIndexList currentIndexes;
                for (const QPersistentModelIndex& persistentIndex : persistentIndexes) {
                    if (persistentIndex.isValid()) {
                        currentIndexes.append(QModelIndex(persistentIndex));
                    }
                }
                SHORTCUT_MODEL->removeNodes(currentIndexes);
            }
        });
    }
}