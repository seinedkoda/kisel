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
        createShortcutFromExeFile();
    });
    layout->addWidget(createShortcutButton);
}

void ShortcutsListWidget::onContextMenuRequest(const QPoint& pos)
{
    const QModelIndexList selectedIndexes = m_proxyModel->mapSelectionToSource(m_treeView->selectionModel()->selection()).indexes();
    const QModelIndex currentIndex = m_proxyModel->mapToSource(m_treeView->currentIndex());
    const ShortcutNode* currentNode = SHORTCUT_MODEL->node(currentIndex);

    QMenu menu(this);

    if (selectedIndexes.isEmpty() || currentNode == nullptr) {
        QAction* refreshAction = menu.addAction(QIcon::fromTheme("view-refresh"), tr("Refresh"));
        connect(refreshAction, &QAction::triggered, this, [] { SHORTCUT_MODEL->reload(); });
        menu.exec(QCursor::pos());
        return;
    }

    bool isShortcut = currentNode->type() == ShortcutNode::Type::Shortcut;
    bool isFolder = currentNode->type() == ShortcutNode::Type::Folder;
    bool isLibrary = currentNode->type() == ShortcutNode::Type::Library;

    if (isShortcut || isFolder) {
        QAction* editAction = menu.addAction(QIcon::fromTheme("edit"), tr("Edit"));
        connect(editAction, &QAction::triggered, this, [this, currentNode, currentIndex, isShortcut] {
            if (isShortcut) {
                auto* editShortcutDialog = new EditShortcutDialog(currentNode->shortcut(), this);
                if (editShortcutDialog->exec() == QDialog::Accepted) {
                    emit SHORTCUT_MODEL->dataChanged(currentIndex, currentIndex, { Qt::DisplayRole, Qt::DecorationRole });
                }
            } else {
                bool ok = false;
                QString newName = QInputDialog::getText(this, tr("Rename folder"), tr("New name:"), QLineEdit::Normal, currentNode->name(), &ok);
                if (ok) {
                    SHORTCUT_MODEL->renameFolder(currentIndex, newName);
                }
            }
        });
    }

    if (isFolder || isLibrary) {
        QMenu* createMenu = menu.addMenu(QIcon::fromTheme("list-add"), tr("Create "));

        if (currentNode->type() == ShortcutNode::Type::Folder
            || currentNode->type() == ShortcutNode::Type::Library) {
            QAction* createFolderAction = createMenu->addAction(tr("Folder..."));
            connect(createFolderAction, &QAction::triggered, this, [this, currentIndex] {
                bool ok = false;
                QString name = QInputDialog::getText(this, tr("New folder"), tr("Name:"), QLineEdit::Normal, QString(), &ok);
                if (ok) {
                    SHORTCUT_MODEL->createFolder(currentIndex, name);
                }
            });
        }

        QAction* createShortcutAction = createMenu->addAction(tr("Shortcut..."));
        connect(createShortcutAction, &QAction::triggered, this, [this, currentIndex] {
            createShortcutFromExeFile(currentIndex);
        });
    }

    if (isShortcut) {
        QMenu* shortcutOpenMenu = menu.addMenu(QIcon::fromTheme("document-open-folder"), tr("Open "));

        QAction* openShortcutAction = shortcutOpenMenu->addAction(tr("Shortcut file"));
        connect(openShortcutAction, &QAction::triggered, this, [currentNode] {
            QDesktopServices::openUrl(QUrl::fromLocalFile(QFileInfo(currentNode->path()).path()));
        });

        QAction* openExeFileAction = shortcutOpenMenu->addAction(tr("Executable file"));
        connect(openExeFileAction, &QAction::triggered, this, [currentNode] {
            QDesktopServices::openUrl(QUrl::fromLocalFile(QFileInfo(currentNode->shortcut()->exeFilePath()).path()));
        });

        QAction* openPrefixAction = shortcutOpenMenu->addAction(tr("Prefix folder"));
        connect(openPrefixAction, &QAction::triggered, this, [currentNode] {
            QDesktopServices::openUrl(QUrl::fromLocalFile(currentNode->shortcut()->prefixPath()));
        });
    } else {
        QAction* openFolderAction = menu.addAction(QIcon::fromTheme("document-open-folder"), tr("Open "));
        connect(openFolderAction, &QAction::triggered, this, [currentNode] {
            QDesktopServices::openUrl(QUrl::fromLocalFile(currentNode->path()));
        });
    }

    if (isShortcut || isFolder) {
        menu.addSeparator();

        QAction* deleteAction = menu.addAction(QIcon::fromTheme("entry-delete"), tr("Delete..."));
        connect(deleteAction, &QAction::triggered, this, [this, selectedIndexes] {
            if (QMessageBox::question(this, tr("Confirm"), tr("Delete selected items?")) == QMessageBox::Yes) {
                SHORTCUT_MODEL->removeNodes(selectedIndexes);
            }
        });
    }

    menu.exec(QCursor::pos());
}

void ShortcutsListWidget::createShortcutFromExeFile(const QModelIndex& parentIndex)
{
    QFileInfo exeFileInfo = ExecutableFile::getExecutableFileInfo(this, QDir::homePath());
    if (exeFileInfo.exists()) {
        auto* createShortcutsDialog = new CreateShortcutsDialog(exeFileInfo.path(), parentIndex, this);
        createShortcutsDialog->exec();
        createShortcutsDialog->deleteLater();
    } else {
        QMessageBox::critical(this, tr("Error"), tr("An unsuitable executable file has been selected"));
    }
}
