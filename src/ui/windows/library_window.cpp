#include "library_window.hpp"

#include <QAction>
#include <QActionGroup>
#include <QDesktopServices>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QMessageBox>
#include <QPushButton>
#include <QSizePolicy>
#include <QStatusBar>
#include <QTimer>
#include <QVBoxLayout>

#include "core/appsystem/app_system.hpp"
#include "core/shortcuts/shortcut_model.hpp"
#include "ui/dialogs/about/about_app_dialog.hpp"
#include "ui/dialogs/settings/app_settings_dialog.hpp"
#include "ui/dialogs/settings/prefix_settings_dialog.hpp"
#include "ui/dialogs/shortcuts/create_shortcuts_dialog.hpp"
#include "ui/dialogs/shortcuts/edit_shortcut_dialog.hpp"
#include "ui/lists/proton_list_widget.hpp"
#include "ui/primitives/line.hpp"
#include "ui/windows/single_mode_window.hpp"

using namespace Qt::StringLiterals;
using namespace kisel;

LibraryWindow::LibraryWindow(QPointer<RunItem> runItem)
    : QMainWindow(nullptr)
    , m_runItem(std::move(runItem))
    , m_lastExeSearchPath(QDir::homePath())
    , m_searchModel(new ShortcutSearchModel(this))
    , m_goBackButton(new QToolButton(this))
    , m_goForwardButton(new QToolButton(this))
    , m_goHomeButton(new QToolButton(this))
    , m_goUpButton(new QToolButton(this))
    , m_backAction(new QAction(QIcon::fromTheme("go-previous"), tr("Back"), this))
    , m_forwardAction(new QAction(QIcon::fromTheme("go-next"), tr("Forward"), this))
    , m_upAction(new QAction(QIcon::fromTheme("go-up"), tr("Up"), this))
    , m_homeAction(new QAction(QIcon::fromTheme("go-home"), tr("Home"), this))
    , m_currentLocationButton(new QToolButton(this))
    , m_createShortcutAction(new QAction(QIcon::fromTheme("list-add"), tr("Create shortcut"), this))
    , m_createFolderAction(new QAction(QIcon::fromTheme("folder-new"), tr("Create folder"), this))
    , m_openCurrentLocationAction(new QAction(QIcon::fromTheme("document-open-folder"), tr("Open"), this))
    , m_refreshAction(new QAction(QIcon::fromTheme("view-refresh"), tr("Refresh")))
    , m_searchLineEdit(new QLineEdit(this))
    , m_searchView(new QListView(this))
    , m_viewStack(new QStackedWidget(this))
    , m_listView(new QListView(this))
    , m_runStopButton(new QToolButton(this))
    , m_runAction(new QAction(QIcon::fromTheme("media-playback-start"), tr("Run"), this))
    , m_stopAction(new QAction(QIcon::fromTheme("media-playback-stop"), tr("Stop"), this))
    , m_clearExeAction(new QAction(QIcon::fromTheme("edit-clear"), tr("Clear")))
    , m_browseExePathButton(new QToolButton(this))
    , m_viewModeAction(new QAction(this))
    , m_itemDelegate(new LibraryItemDelegate(m_listView))
{
    setWindowTitle(tr("Library"));
    setAttribute(Qt::WA_DeleteOnClose);

    auto* centralWidget = new QWidget(this);
    setCentralWidget(centralWidget);

    auto* layout = new QVBoxLayout(centralWidget);

    auto* toolBarWidget = new QWidget(this);
    layout->addWidget(toolBarWidget);

    auto* toolBarLayout = new QHBoxLayout(toolBarWidget);
    toolBarLayout->setAlignment(Qt::AlignLeft);
    toolBarLayout->setContentsMargins(0, 0, 0, 0);

    m_goBackButton->setDefaultAction(m_backAction);
    m_goBackButton->setAutoRaise(true);
    m_backAction->setShortcut(QKeySequence::Back);
    connect(m_backAction, &QAction::triggered, this, &LibraryWindow::onBack);
    toolBarLayout->addWidget(m_goBackButton);

    m_goForwardButton->setDefaultAction(m_forwardAction);
    m_goForwardButton->setAutoRaise(true);
    m_forwardAction->setShortcut(QKeySequence::Forward);
    connect(m_forwardAction, &QAction::triggered, this, &LibraryWindow::onForward);
    toolBarLayout->addWidget(m_goForwardButton);

    m_goUpButton->setDefaultAction(m_upAction);
    m_goUpButton->setAutoRaise(true);
    m_upAction->setShortcut(QKeySequence(Qt::ALT | Qt::Key_Up));
    connect(m_upAction, &QAction::triggered, this, &LibraryWindow::onUp);
    toolBarLayout->addWidget(m_goUpButton);

    m_goHomeButton->setDefaultAction(m_homeAction);
    m_goHomeButton->setAutoRaise(true);
    m_homeAction->setShortcut(QKeySequence(Qt::ALT | Qt::Key_Home));
    connect(m_homeAction, &QAction::triggered, this, &LibraryWindow::onHome);
    toolBarLayout->addWidget(m_goHomeButton);

    m_currentLocationButton->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    m_currentLocationButton->setPopupMode(QToolButton::InstantPopup);
    m_currentLocationButton->addAction(m_createShortcutAction);
    connect(m_createShortcutAction, &QAction::triggered, this, &LibraryWindow::onCreateShortcut);
    m_currentLocationButton->addAction(m_createFolderAction);
    connect(m_createFolderAction, &QAction::triggered, this, &LibraryWindow::onCreateFolder);
    m_currentLocationButton->addAction(m_openCurrentLocationAction);
    connect(m_openCurrentLocationAction, &QAction::triggered, this, &LibraryWindow::onOpenCurrentLocation);
    m_currentLocationButton->addAction(m_refreshAction);
    connect(m_refreshAction, &QAction::triggered, this, &LibraryWindow::onRefresh);
    m_currentLocationButton->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    toolBarLayout->addWidget(m_currentLocationButton);

    auto* sortWidget = new QWidget(this);
    layout->addWidget(sortWidget);

    auto* sortLayout = new QHBoxLayout(sortWidget);
    sortLayout->setContentsMargins(0, 0, 0, 0);

    auto* viewOptionsMenu = new QMenu(this);

    auto* modeGroup = new QActionGroup(this);
    modeGroup->setExclusive(true);

    auto* listModeAction = viewOptionsMenu->addAction(QIcon::fromTheme("view-list-details"), tr("List"));
    listModeAction->setCheckable(true);
    listModeAction->setActionGroup(modeGroup);
    listModeAction->setData(QListView::ListMode);

    auto* iconModeAction = viewOptionsMenu->addAction(QIcon::fromTheme("view-list-icons"), tr("Icons"));
    iconModeAction->setCheckable(true);
    iconModeAction->setActionGroup(modeGroup);
    iconModeAction->setData(QListView::IconMode);

    connect(modeGroup, &QActionGroup::triggered, this, [this](QAction* action) {
        applyViewOptions(action->data().value<QListView::ViewMode>(), m_itemDelegate->iconExtent());
    });

    connect(m_viewModeAction, &QAction::triggered, this, [this, iconModeAction, listModeAction] {
        if (m_listView->viewMode() == QListView::ListMode) {
            iconModeAction->trigger();
        } else {
            listModeAction->trigger();
        }
        APP_SETTINGS->setLibraryViewMode(m_listView->viewMode());
    });

    viewOptionsMenu->addSeparator();

    auto* sizeGroup = new QActionGroup(this);
    sizeGroup->setExclusive(true);

    auto* size32Action = viewOptionsMenu->addAction("32x32"_L1);
    size32Action->setCheckable(true);
    size32Action->setActionGroup(sizeGroup);
    size32Action->setData(32);

    auto* size48Action = viewOptionsMenu->addAction("48x48"_L1);
    size48Action->setCheckable(true);
    size48Action->setActionGroup(sizeGroup);
    size48Action->setData(48);

    auto* size64Action = viewOptionsMenu->addAction("64x64"_L1);
    size64Action->setCheckable(true);
    size64Action->setActionGroup(sizeGroup);
    size64Action->setData(64);

    connect(sizeGroup, &QActionGroup::triggered, this, [this](QAction* action) {
        int iconExtent = action->data().toInt();
        applyViewOptions(m_listView->viewMode(), iconExtent);
        APP_SETTINGS->setLibraryIconSize(iconExtent);
    });

    auto* listViewButton = new QToolButton(this);
    listViewButton->setMenu(viewOptionsMenu);
    listViewButton->setDefaultAction(m_viewModeAction);
    listViewButton->setAutoRaise(true);
    listViewButton->setToolButtonStyle(Qt::ToolButtonIconOnly);
    listViewButton->setPopupMode(QToolButton::MenuButtonPopup);
    sortLayout->addWidget(listViewButton, Qt::AlignRight);

    m_searchLineEdit->setPlaceholderText(tr("Search by name"));
    m_searchLineEdit->setClearButtonEnabled(true);
    sortLayout->addWidget(m_searchLineEdit);

    auto* debounce = new QTimer(this);
    debounce->setSingleShot(true);
    debounce->setInterval(150);

    connect(m_searchLineEdit, &QLineEdit::textChanged, debounce, [debounce] {
        debounce->start();
    });

    connect(debounce, &QTimer::timeout, this, [this] {
        const QString text = m_searchLineEdit->text().trimmed();
        if (text.isEmpty()) {
            m_viewStack->setCurrentWidget(m_listView);
            return;
        }
        m_searchModel->setFilter(text);
        m_viewStack->setCurrentWidget(m_searchView);
    });

    m_searchView->setModel(m_searchModel);
    m_searchView->setViewMode(QListView::ListMode);
    m_searchView->setUniformItemSizes(true);
    m_searchView->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(m_searchView, &QListView::activated, this, &LibraryWindow::onSearchResultActivated);

    m_listView->setModel(SHORTCUT_MODEL);
    m_listView->setRootIndex(SHORTCUT_MODEL->libraryIndex());
    m_listView->setUniformItemSizes(true);
    m_listView->setResizeMode(QListView::Adjust);
    m_listView->setItemDelegate(m_itemDelegate);
    m_listView->setContextMenuPolicy(Qt::CustomContextMenu);
    m_listView->setDragEnabled(true);
    m_listView->setAcceptDrops(true);
    m_listView->setDropIndicatorShown(true);
    m_listView->setDragDropMode(QAbstractItemView::InternalMove);
    // m_listView->setSelectionMode(QAbstractItemView::ExtendedSelection);
    connect(m_listView, &QListView::customContextMenuRequested, this, &LibraryWindow::onContextMenuRequested);
    connect(m_listView->selectionModel(), &QItemSelectionModel::currentChanged, this, &LibraryWindow::onCurrentChanged);
    connect(m_listView, &QListView::activated, this, [this](const QModelIndex& index) {
        auto* node = SHORTCUT_MODEL->node(index);
        if (node->type() == ShortcutNode::Type::Shortcut) {
            onRun();
        } else {
            navigateTo(index);
        }
    });

    m_viewStack->addWidget(m_listView);
    m_viewStack->addWidget(m_searchView);
    layout->addWidget(m_viewStack);

    auto* bottomWidget = new QWidget(this);
    layout->addWidget(bottomWidget);

    auto* bottomLayout = new QHBoxLayout(bottomWidget);
    bottomLayout->setContentsMargins(0, 0, 0, 0);

    m_runStopButton->setDefaultAction(m_runAction);
    m_runStopButton->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    m_runStopButton->setPopupMode(QToolButton::MenuButtonPopup);
    m_runAction->setDisabled(true);
    bottomLayout->addWidget(m_runStopButton);

    auto* runMenu = new QMenu(this);
    m_runStopButton->setMenu(runMenu);

    runMenu->addAction(m_clearExeAction);
    connect(m_clearExeAction, &QAction::triggered, this, [this] {
        m_listView->clearSelection();
        m_runItem->setExecutablePath(QString());
        m_runItem->setPrefixPath(QString());
        m_runItem->setProtonPath(QString());
        m_runAction->setDisabled(true);
    });

    connect(m_runAction, &QAction::triggered, this, &LibraryWindow::onRun);
    connect(m_stopAction, &QAction::triggered, this, &LibraryWindow::onStop);

    m_browseExePathButton->setToolTip(tr("Select executable file"));
    m_browseExePathButton->setIcon(QIcon::fromTheme("document-open"));
    bottomLayout->addWidget(m_browseExePathButton);
    connect(m_browseExePathButton, &QToolButton::clicked, this, &LibraryWindow::onBrowseExePath);

    connect(m_runItem, &RunItem::executableChanged, this, &LibraryWindow::onExecutableChanged);

    bottomLayout->addWidget(new Line(this, true));

    auto* singleModeButton = new QToolButton(this);
    singleModeButton->setToolTip(tr("Switch the window to single mode"));
    singleModeButton->setIcon(QIcon::fromTheme("widget-alternatives"));
    bottomLayout->addWidget(singleModeButton);
    connect(singleModeButton, &QToolButton::clicked, this, &LibraryWindow::onSingleModeTriggered);

    bottomLayout->addStretch();

    auto* versionLabel = new QLabel(tr("Version: %1").arg(APP_VERSION), this);
    versionLabel->setEnabled(false);
    bottomLayout->addWidget(versionLabel);

    auto* aboutAppDialogButton = new QToolButton(this);
    aboutAppDialogButton->setIcon(QIcon::fromTheme("help-about"));
    bottomLayout->addWidget(aboutAppDialogButton);
    connect(aboutAppDialogButton, &QToolButton::clicked, this, [this] {
        auto* aboutDialog = new AboutAppDialog(this);
        aboutDialog->exec();
    });

    auto* appSettingsDialogButton = new QToolButton(this);
    appSettingsDialogButton->setToolTip(tr("Application settings"));
    appSettingsDialogButton->setIcon(QIcon::fromTheme("configure"));
    bottomLayout->addWidget(appSettingsDialogButton);
    connect(appSettingsDialogButton, &QToolButton::clicked, this, [this] {
        auto* appSettingsDialog = new AppSettingsDialog(this);
        appSettingsDialog->exec();
    });

    connect(RUN_MANAGER, &RunManager::processStarted, this, &LibraryWindow::onProcessStarted);
    connect(RUN_MANAGER, &RunManager::processFinished, this, &LibraryWindow::onProcessFinished);
    connect(RUN_MANAGER, &RunManager::runError, this, &LibraryWindow::onRunError);

    applyViewOptions(static_cast<QListView::ViewMode>(APP_SETTINGS->getLibraryViewMode()), APP_SETTINGS->getLibraryIconSize());

    navigateTo(SHORTCUT_MODEL->libraryIndex(), false);

    onExecutableChanged(m_runItem->exeFile());
}

void LibraryWindow::navigateTo(const QModelIndex& index, bool addToHistory)
{
    m_listView->setRootIndex(index);

    ShortcutNode* currentNode = SHORTCUT_MODEL->node(index);
    if (currentNode != nullptr) {
        m_currentPath = QUrl::fromLocalFile(currentNode->path());
        m_currentLocationButton->setIcon(index.data(Qt::DecorationRole).value<QIcon>());
        m_currentLocationButton->setText(ShortcutSearchModel::pathOf(index));
        m_currentLocationButton->setEnabled(true);
        ShortcutNode::Type type = currentNode->type();
        bool canCreateFolder = (type == ShortcutNode::Type::Folder || type == ShortcutNode::Type::Library);
        m_createFolderAction->setEnabled(canCreateFolder);
    } else {
        m_currentPath = QUrl();
        m_currentLocationButton->setText("/"_L1);
        m_currentLocationButton->setIcon(QIcon());
        m_currentLocationButton->setDisabled(true);
    }

    if (addToHistory) {
        while (m_history.count() > m_historyPos + 1) {
            m_history.removeLast();
        }

        if (m_history.isEmpty() || m_history.last() != index) {
            m_history.append(index);
            m_historyPos = static_cast<int>(m_history.count()) - 1;
        }
    }

    updateNavActions();
}

void LibraryWindow::onBack()
{
    if (m_historyPos <= 0) {
        return;
    }
    --m_historyPos;
    navigateTo(m_history.at(m_historyPos), false);
    updateNavActions();
}

void LibraryWindow::onForward()
{
    if (m_historyPos >= m_history.count() - 1) {
        return;
    }
    ++m_historyPos;
    navigateTo(m_history.at(m_historyPos), false);
    updateNavActions();
}

void LibraryWindow::onUp()
{
    const QModelIndex current = m_listView->rootIndex();
    if (!current.isValid()) {
        return;
    }

    const QModelIndex parent = current.parent();
    navigateTo(parent);
}

void LibraryWindow::onHome()
{
    navigateTo(SHORTCUT_MODEL->libraryIndex());
}

void LibraryWindow::updateNavActions()
{
    m_backAction->setEnabled(m_historyPos > 0);
    m_forwardAction->setEnabled(m_historyPos < m_history.count() - 1);

    QModelIndex rootIndex = m_listView->rootIndex();
    m_upAction->setDisabled(!rootIndex.isValid());
    m_homeAction->setDisabled(rootIndex == SHORTCUT_MODEL->libraryIndex());
}

void LibraryWindow::onSearchResultActivated(const QModelIndex& proxyIndex)
{
    const QModelIndex sourceIndex = m_searchModel->sourceIndex(proxyIndex.row());
    if (!sourceIndex.isValid()) {
        return;
    }

    if (m_listView->model()->rowCount(sourceIndex) > 0) {
        m_searchLineEdit->clear();
        navigateTo(sourceIndex);
    } else {
        m_searchLineEdit->clear();
        navigateTo(sourceIndex.parent());
        m_listView->setCurrentIndex(sourceIndex);
    }
}

void LibraryWindow::onCreateShortcut()
{
    QFileInfo exeFileInfo = ExecutableFile::getExecutableFileInfo(this, m_lastExeSearchPath);
    if (exeFileInfo.exists()) {
        auto* createShortcutsDialog = new CreateShortcutsDialog(exeFileInfo.absoluteFilePath(), m_listView->rootIndex(), this);
        createShortcutsDialog->exec();
        createShortcutsDialog->deleteLater();
    } else {
        QMessageBox::critical(this, tr("Error"), tr("An unsuitable executable file has been selected"));
    }
}

void LibraryWindow::onCreateFolder()
{
    bool ok = false;
    QString name = QInputDialog::getText(this, tr("New folder"), tr("Name:"), QLineEdit::Normal, QString(), &ok);
    if (ok) {
        SHORTCUT_MODEL->createFolder(m_listView->rootIndex(), name);
    }
}

void LibraryWindow::onOpenCurrentLocation()
{
    QDesktopServices::openUrl(m_currentPath);
}

void LibraryWindow::onRefresh()
{
    SHORTCUT_MODEL->reload();
    navigateTo(SHORTCUT_MODEL->libraryIndex(), false);
}

void LibraryWindow::onCurrentChanged(const QModelIndex& current, const QModelIndex& previous)
{
    const ShortcutNode* currentNode = SHORTCUT_MODEL->node(current);
    bool isShortcut = currentNode->type() == ShortcutNode::Type::Shortcut;

    if (isShortcut) {
        const Shortcut* shortcut = currentNode->shortcut();
        m_runItem->setExecutablePath(shortcut->exeFilePath());
        m_runItem->setPrefixPath(shortcut->prefixPath());
        m_runItem->setPreferredProton();
        statusBar()->showMessage(tr("Shortcut selected: %1").arg(shortcut->name()));
    } else {
        m_runItem->setExecutablePath(QString());
        m_runItem->setPrefixPath(QString());
        m_runItem->setProtonPath(QString());
        statusBar()->showMessage(tr("Folder selected: %1").arg(currentNode->name()));
    }

    m_runAction->setEnabled(isShortcut);
}

void LibraryWindow::onContextMenuRequested(const QPoint& pos)
{
    QModelIndex index = m_listView->indexAt(pos);
    ShortcutNode* currentNode = SHORTCUT_MODEL->node(index);

    if (currentNode == nullptr) {
        return;
    }

    bool isShortcut = currentNode->type() == ShortcutNode::Type::Shortcut;
    bool isFolder = currentNode->type() == ShortcutNode::Type::Folder;

    QMenu menu(this);

    if (isShortcut || isFolder) {
        QAction* editAction = menu.addAction(QIcon::fromTheme("edit"), tr("Edit"));
        connect(editAction, &QAction::triggered, this, [this, currentNode, index, isShortcut] {
            if (isShortcut) {
                auto* editShortcutDialog = new EditShortcutDialog(currentNode->shortcut(), this);
                if (editShortcutDialog->exec() == QDialog::Accepted) {
                    emit SHORTCUT_MODEL->dataChanged(index, index, { Qt::DisplayRole, Qt::DecorationRole });
                }
            } else {
                bool ok = false;
                QString newName = QInputDialog::getText(this, tr("Rename folder"), tr("New name:"), QLineEdit::Normal, currentNode->name(), &ok);
                if (ok) {
                    SHORTCUT_MODEL->renameFolder(index, newName);
                }
            }
        });
    }

    if (isShortcut) {
        QAction* configAction = menu.addAction(QIcon::fromTheme("configure"), tr("Configure"));
        connect(configAction, &QAction::triggered, this, [this, currentNode] {
            Prefix prefix(currentNode->shortcut()->prefixPath());
            auto* prefixSettingsDialog = new PrefixSettingsDialog(prefix, this);
            prefixSettingsDialog->exec();
        });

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

        QAction* deleteAction = menu.addAction(QIcon::fromTheme("entry-delete"), tr("Delete"));
        connect(deleteAction, &QAction::triggered, this, [this, index] {
            if (QMessageBox::question(this, tr("Confirm"), tr("Delete selected item?")) == QMessageBox::Yes) {
                SHORTCUT_MODEL->removeNodes({ index });
            }
        });
    }

    menu.exec(m_listView->viewport()->mapToGlobal(pos));
}

void LibraryWindow::applyViewOptions(QListView::ViewMode mode, int iconExtent)
{
    m_listView->setViewMode(mode);
    m_listView->setIconSize(QSize(iconExtent, iconExtent));
    m_itemDelegate->setViewOptions(mode, iconExtent);
    m_viewModeAction->setIcon(mode == QListView::IconMode ? QIcon::fromTheme("view-list-icons") : QIcon::fromTheme("view-list-details"));

    if (mode == QListView::IconMode) {
        m_listView->setWrapping(true);
    } else {
        m_listView->setWrapping(false);
    }

    m_listView->doItemsLayout();
    m_listView->viewport()->update();
}

void LibraryWindow::onBrowseExePath()
{
    QFileInfo exeFileInfo = ExecutableFile::getExecutableFileInfo(this, m_lastExeSearchPath);
    if (exeFileInfo.exists()) {
        m_lastExeSearchPath = exeFileInfo.dir().path();
        m_listView->clearSelection();
        m_runItem->setExecutablePath(exeFileInfo.absoluteFilePath());
        m_runItem->setPreferredPrefix(); // Auto-select prefix for executable
        m_runItem->setPreferredProton();
    }
}

void LibraryWindow::onExecutableChanged(const kisel::ExecutableFile& exeFile)
{
    bool isValid = exeFile.isValid();
    if (isValid) {
        m_runAction->setToolTip(tr("Run executable file: %1").arg(exeFile.name()));
        statusBar()->showMessage(tr("Selected file: %1").arg(exeFile.name()));
    } else {
        m_runAction->setToolTip(tr("Run executable file"));
        statusBar()->showMessage(tr("Select an item to launch"));
    }

    m_runAction->setEnabled(exeFile.isValid());
}

void LibraryWindow::onRun()
{
    m_taskId = RUN_MANAGER->startExe(*m_runItem);
}

void LibraryWindow::onStop()
{
    RUN_MANAGER->stop(m_taskId);
}

void LibraryWindow::onProcessStarted(const QUuid& taskId, const QString& taskName, quint64 processId)
{
    if (m_taskId != taskId) {
        return;
    }

    m_taskName = taskName;
    statusBar()->showMessage(tr("In progress: %1").arg(m_taskName));
    m_runStopButton->setDefaultAction(m_stopAction);
    m_browseExePathButton->setDisabled(true);

    if (APP_SETTINGS->getHideAfterRun()) {
        hide();
    }
}

void LibraryWindow::onProcessFinished(const QUuid& taskId)
{
    if (m_taskId != taskId) {
        return;
    }

    statusBar()->showMessage(tr("Process finished: %1").arg(m_taskName));
    m_runStopButton->setDefaultAction(m_runAction);
    m_browseExePathButton->setEnabled(true);
    show();
}

void LibraryWindow::onRunError(const QUuid& taskId, kisel::RunManager::RunError error, const QString& errorText)
{
    if (m_taskId != taskId) {
        return;
    }

    static QString errorTitle = tr("Running error");
    switch (error) {
    case RunManager::RunError::InvalidExecutable:
        QMessageBox::critical(this, errorTitle, tr("The executable file is not valid"));
        break;
    case RunManager::RunError::PrefixWriteError:
        QMessageBox::critical(this, errorTitle, tr("Failed to write prefix"));
        break;
    case RunManager::RunError::ProtonFileNotFound: {
        auto answer = QMessageBox::question(
            this,
            errorTitle,
            tr("The main \"proton\" file was not found, open the window for managing compatibility tools?"));
        if (answer == QMessageBox::Yes) {
            auto* protonListWidget = new ProtonListWidget();
            protonListWidget->resize(400, protonListWidget->height());
            protonListWidget->show();
        }
        break;
    }
    case RunManager::RunError::UmuNotFound:
        QMessageBox::critical(this, errorTitle, tr("\"umu-run\" not found"));
        break;
    case RunManager::RunError::WineNotFound:
        QMessageBox::critical(this, errorTitle, tr("\"wine\" not found"));
        break;
    case RunManager::RunError::WinetricksNotFound:
        QMessageBox::critical(this, errorTitle, tr("\"winetricks\" not found. Please install this package and try again"));
        break;
    case RunManager::RunError::FailedToStart:
        QMessageBox::critical(this, errorTitle, tr("Failed to start process: %1").arg(errorText));
        break;
    case RunManager::RunError::Crashed:
        QMessageBox::critical(this, errorTitle, tr("Process error: %1").arg(errorText));
        break;
    case RunManager::RunError::Timedout:
        QMessageBox::critical(this, errorTitle, tr("Process timeout: %1").arg(errorText));
        break;
    case RunManager::RunError::ReadError:
        QMessageBox::critical(this, errorTitle, tr("Process read error: %1").arg(errorText));
        break;
    case RunManager::RunError::WriteError:
        QMessageBox::critical(this, errorTitle, tr("Process write error: %1").arg(errorText));
        break;
    default:
        QMessageBox::critical(this, errorTitle, tr("Unknown error: %1").arg(errorText));
        break;
    }
}

void LibraryWindow::onSingleModeTriggered()
{
    auto* singleModeWindow = new SingleModeWindow(m_runItem);
    singleModeWindow->show();
    close();
}
