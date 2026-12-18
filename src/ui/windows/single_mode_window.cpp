#include "single_mode_window.hpp"

#include <QDesktopServices>
#include <QFileInfo>
#include <QGridLayout>
#include <QGroupBox>
#include <QLabel>
#include <QMenu>
#include <QMessageBox>
#include <QSizePolicy>
#include <QVBoxLayout>
#include <utility>

#include "core/appsystem/app_system.hpp"
#include "core/compatibilitytools/proton_model.hpp"
#include "core/run/run_manager.hpp"
#include "core/settings/app_settings.hpp"
#include "ui/dialogs/about/about_app_dialog.hpp"
#include "ui/dialogs/prefixes/prefix_components_dialog.hpp"
#include "ui/dialogs/settings/app_settings_dialog.hpp"
#include "ui/dialogs/settings/prefix_settings_dialog.hpp"
#include "ui/dialogs/shortcuts/create_shortcuts_dialog.hpp"
#include "ui/lists/prefix_list_widget.hpp"
#include "ui/lists/proton_list_widget.hpp"
#include "ui/primitives/line.hpp"
#include "ui/windows/library_window.hpp"

using namespace Qt::StringLiterals;
using namespace kisel;

SingleModeWindow::SingleModeWindow(QPointer<RunItem> runItem)
    : QMainWindow(nullptr)
    , m_runItem(std::move(runItem))
    , m_exeIconSize(64, 64)
    , m_unknownExePixmap(QIcon::fromTheme("unknown").pixmap(m_exeIconSize))
    , m_lastExeSearchPath(QDir::homePath())
    , m_exeIconLabel(new QLabel(this))
    , m_exeNameLabel(new QLabel(tr("The program is not selected"), this))
    , m_runAction(new QAction(QIcon::fromTheme("media-playback-start"), tr("Run"), this))
    , m_stopAction(new QAction(QIcon::fromTheme("media-playback-stop"), tr("Stop"), this))
    , m_runStopButton(new QToolButton(this))
    , m_createShortcutButton(new QToolButton(this))
    , m_browseExePathButton(new QToolButton(this))
    , m_prefixTypeComboBox(new QComboBox(this))
    , m_prefixComboBox(new QComboBox(this))
    , m_prefixSettingsButton(new QToolButton(this))
    , m_prefixSettingsAction(new QAction(QIcon::fromTheme("configure"), tr("Configure"), this))
    , m_prefixMenuButton(new QToolButton(this))
    , m_ctComboBox(new QComboBox(this))
    , m_ctListButton(new QToolButton(this))
{
    setAttribute(Qt::WA_DeleteOnClose);

    auto* centralWidget = new QWidget(this);
    setCentralWidget(centralWidget);

    auto* layout = new QVBoxLayout(centralWidget);

    auto* exeWidget = new QWidget(this);
    layout->addWidget(exeWidget);

    auto* exeLayout = new QGridLayout(exeWidget);
    exeLayout->setAlignment(Qt::AlignLeft);

    m_exeIconLabel->setFixedSize(m_exeIconSize);
    m_exeIconLabel->setScaledContents(true);
    m_exeIconLabel->setPixmap(m_unknownExePixmap);
    exeLayout->addWidget(m_exeIconLabel, 0, 0, 2, 1);

    exeLayout->addWidget(new Line(this, true), 0, 1, 2, 1);

    exeLayout->addWidget(m_exeNameLabel, 0, 2);

    auto* runActionsWidget = new QWidget(this);
    exeLayout->addWidget(runActionsWidget, 1, 2);

    auto* runActionsLayout = new QHBoxLayout(runActionsWidget);
    runActionsLayout->setAlignment(Qt::AlignLeft);
    runActionsLayout->setContentsMargins(0, 0, 0, 0);

    connect(m_runAction, &QAction::triggered, this, &SingleModeWindow::onRunTriggered);
    connect(m_stopAction, &QAction::triggered, this, &SingleModeWindow::onStopTriggered);

    auto* exeMenu = new QMenu(this);

    auto* clearExePathAction = exeMenu->addAction(QIcon::fromTheme("edit-clear"), tr("Clear"));
    connect(clearExePathAction, &QAction::triggered, this, &SingleModeWindow::onClearExePathTriggered);

    m_runStopButton->setDefaultAction(m_runAction);
    m_runStopButton->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    m_runStopButton->setMenu(exeMenu);
    m_runStopButton->setPopupMode(QToolButton::MenuButtonPopup);
    runActionsLayout->addWidget(m_runStopButton);

    m_createShortcutButton->setIcon(QIcon::fromTheme("insert-link"));
    m_createShortcutButton->setToolTip(tr("Create shortcut"));
    m_createShortcutButton->setDisabled(true);
    runActionsLayout->addWidget(m_createShortcutButton);
    connect(m_createShortcutButton, &QToolButton::clicked, this, &SingleModeWindow::onCreateShortcutClicked);

    m_browseExePathButton->setToolTip(tr("Select executable file"));
    m_browseExePathButton->setIcon(QIcon::fromTheme("document-open"));
    runActionsLayout->addWidget(m_browseExePathButton);
    connect(m_browseExePathButton, &QToolButton::clicked, this, &SingleModeWindow::onBrowseExePath);

    auto* environmentGroupBox = new QGroupBox(tr("Environment"), this);
    environmentGroupBox->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    layout->addWidget(environmentGroupBox);

    auto* environmentLayout = new QGridLayout(environmentGroupBox);
    environmentLayout->setAlignment(Qt::AlignTop);

    auto* prefixLabel = new QLabel(tr("Prefix"), this);
    environmentLayout->addWidget(prefixLabel, 0, 0);

    auto* prefixTypeWidget = new QWidget(this);
    environmentLayout->addWidget(prefixTypeWidget, 1, 0, 1, 3);

    auto* prefixTypeLayout = new QHBoxLayout(prefixTypeWidget);
    prefixTypeLayout->setContentsMargins(0, 0, 0, 0);

    auto* prefixTypeLabel = new QLabel(tr("Type"), this);
    prefixTypeLayout->addWidget(prefixTypeLabel);

    m_prefixTypeComboBox->addItems({ tr("Shared"), tr("Individual"), tr("Portable") });
    m_prefixTypeComboBox->setCurrentIndex(APP_SETTINGS->getDefaultPrefixType());
    prefixTypeLayout->addWidget(m_prefixTypeComboBox, 1);
    connect(m_prefixTypeComboBox, &QComboBox::activated, this, &SingleModeWindow::onPrefixTypeActivated);

    m_prefixComboBox->setModel(PREFIX_MODEL);
    environmentLayout->addWidget(m_prefixComboBox, 2, 0);
    connect(m_prefixComboBox, &QComboBox::activated, this, &SingleModeWindow::onPrefixActivated);

    m_prefixSettingsButton->setDefaultAction(m_prefixSettingsAction);
    environmentLayout->addWidget(m_prefixSettingsButton, 2, 1);
    connect(m_prefixSettingsAction, &QAction::triggered, this, &SingleModeWindow::onPrefixConfigureTriggered);

    m_prefixMenuButton->setToolTip(tr("Open prefix menu"));
    m_prefixMenuButton->setIcon(QIcon::fromTheme("open-menu-symbolic"));
    m_prefixMenuButton->setPopupMode(QToolButton::InstantPopup);
    environmentLayout->addWidget(m_prefixMenuButton, 2, 2);

    auto* prefixMenu = new QMenu(m_prefixMenuButton);

    m_prefixToolsMenu = prefixMenu->addMenu(QIcon::fromTheme("tools"), tr("Tools"));

    m_prefixComponentsAction = m_prefixToolsMenu->addAction(QIcon::fromTheme("plugins"), tr("Install components"));
    connect(m_prefixComponentsAction, &QAction::triggered, this, &SingleModeWindow::onPrefixComponentsTriggered);

    auto* winecfgAction = m_prefixToolsMenu->addAction(QIcon::fromTheme("wine-symbolic"), tr("Wine settings"));
    connect(winecfgAction, &QAction::triggered, this, [this] { RUN_MANAGER->startWineCfg(m_runItem->prefixPath()); });

    auto* explorerAction = m_prefixToolsMenu->addAction(QIcon::fromTheme("document-open-folder"), tr("Explorer"));
    connect(explorerAction, &QAction::triggered, this, [this] { RUN_MANAGER->startExplorer(m_runItem->prefixPath()); });

    auto* regeditAction = m_prefixToolsMenu->addAction(QIcon::fromTheme("view-list-text"), tr("Registry"));
    connect(regeditAction, &QAction::triggered, this, [this] { RUN_MANAGER->startRegedit(m_runItem->prefixPath()); });

    auto* uninstallerAction = m_prefixToolsMenu->addAction(QIcon::fromTheme("entry-delete"), tr("Remove programs"));
    connect(uninstallerAction, &QAction::triggered, this, [this] { RUN_MANAGER->startUninstaller(m_runItem->prefixPath()); });

    m_prefixOpenAction = prefixMenu->addAction(QIcon::fromTheme("document-open-folder"), tr("Open in files"));
    connect(m_prefixOpenAction, &QAction::triggered, this, [this] { QDesktopServices::openUrl(QUrl::fromLocalFile(m_runItem->prefixPath())); });

    prefixMenu->addSeparator();

    auto* openPrefixListAction = prefixMenu->addAction(QIcon::fromTheme("view-list-text"), tr("Manage"));
    connect(openPrefixListAction, &QAction::triggered, this, &SingleModeWindow::onPrefixListTriggered);

    m_prefixMenuButton->setMenu(prefixMenu);

    environmentLayout->addWidget(new Line(this), 3, 0, 1, 3);

    auto* ctLabel = new QLabel(tr("Compatibility tool"), this);
    environmentLayout->addWidget(ctLabel, 4, 0, 1, 3);

    m_ctComboBox->setModel(PROTON_MODEL);
    m_ctComboBox->setPlaceholderText(tr("Install a new one →"));
    m_ctComboBox->setCurrentIndex(-1);
    environmentLayout->addWidget(m_ctComboBox, 5, 0, 1, 2);
    connect(PROTON_MODEL, &ProtonModel::rowsInserted, this, &SingleModeWindow::onProtonInstalled);
    connect(m_ctComboBox, &QComboBox::activated, this, &SingleModeWindow::onProtonActivated);

    m_ctListButton->setToolTip(tr("Open the Compatibility Tools window"));
    m_ctListButton->setIcon(QIcon::fromTheme("view-list-details"));
    environmentLayout->addWidget(m_ctListButton, 5, 2);
    connect(m_ctListButton, &QToolButton::clicked, this, &SingleModeWindow::onProtonListClicked);

    auto* bottomWidget = new QWidget(this);
    layout->addWidget(bottomWidget);

    auto* bottomLayout = new QHBoxLayout(bottomWidget);
    bottomLayout->setContentsMargins(0, 0, 0, 0);

    auto* libraryButton = new QToolButton(this);
    libraryButton->setToolTip(tr("Switch the window to library mode"));
    libraryButton->setIcon(QIcon::fromTheme("widget-alternatives"));
    bottomLayout->addWidget(libraryButton);
    connect(libraryButton, &QToolButton::clicked, this, &SingleModeWindow::onLibraryModeTriggered);

    bottomLayout->addStretch();
    auto* appVersionLabel = new QLabel(tr("Version: %1").arg(APP_VERSION), this);
    appVersionLabel->setEnabled(false);
    bottomLayout->addWidget(appVersionLabel);

    auto* aboutAppButton = new QToolButton(this);
    aboutAppButton->setIcon(QIcon::fromTheme("help-about"));
    bottomLayout->addWidget(aboutAppButton);
    connect(aboutAppButton, &QToolButton::clicked, this, &SingleModeWindow::onAboutAppClicked);

    auto* appSettingsWindowButton = new QToolButton(this);
    appSettingsWindowButton->setToolTip(tr("Application settings"));
    appSettingsWindowButton->setIcon(QIcon::fromTheme("configure"));
    bottomLayout->addWidget(appSettingsWindowButton);
    connect(appSettingsWindowButton, &QToolButton::clicked, this, &SingleModeWindow::onAppSettingsClicked);

    connect(RUN_MANAGER, &RunManager::processStarted, this, &SingleModeWindow::onProcessStarted);
    connect(RUN_MANAGER, &RunManager::processFinished, this, &SingleModeWindow::onProcessFinished);
    connect(RUN_MANAGER, &RunManager::runError, this, &SingleModeWindow::onRunError);

    connect(m_runItem, &RunItem::executableChanged, this, &SingleModeWindow::onExecutableChanged);
    connect(m_runItem, &RunItem::prefixChanged, this, &SingleModeWindow::onPrefixChanged);
    connect(m_runItem, &RunItem::protonChanged, this, &SingleModeWindow::onProtonChanged);

    onExecutableChanged(m_runItem->exeFile());
}

void SingleModeWindow::onExecutableChanged(const kisel::ExecutableFile& exeFile)
{
    bool isValid = exeFile.isValid();

    m_exeNameLabel->setEnabled(isValid);
    m_runStopButton->setEnabled(isValid);
    m_createShortcutButton->setEnabled(isValid);
    m_exeNameLabel->setText(isValid ? m_runItem->exeName() : tr("The program is not selected"));

    // Set icon
    if (!isValid || m_runItem->exeIcon().isNull()) {
        m_exeIconLabel->setPixmap(m_unknownExePixmap);
    } else {
        m_exeIconLabel->setPixmap(m_runItem->exeIcon().pixmap(m_exeIconSize));
    }

    // Auto-select prefix for executable
    m_runItem->setPreferredPrefix();
}

void SingleModeWindow::onPrefixChanged(const Prefix& prefix)
{
    const QString prefixName = prefix.name();
    bool prefixIsValid = m_runItem->prefixIsValid();
    bool exeIsValid = m_runItem->exeIsValid();
    Prefix::StorageType type = m_runItem->prefixType();

    if (type == Prefix::StorageType::Individual) {
        m_prefixTypeComboBox->setCurrentIndex(Prefix::StorageType::Individual);
        QString placeholderText = exeIsValid ? prefixName : tr("<Select a program>");
        m_prefixComboBox->setPlaceholderText(placeholderText);
        m_prefixComboBox->setCurrentIndex(-1);
        m_prefixComboBox->setDisabled(true);
    } else if (type == Prefix::StorageType::Portable) {
        m_prefixTypeComboBox->setCurrentIndex(Prefix::StorageType::Portable);
        QString placeholderText = exeIsValid ? AppSettings::PortablePrefixName : tr("<Select a program>");
        m_prefixComboBox->setPlaceholderText(placeholderText);
        m_prefixComboBox->setCurrentIndex(-1);
        m_prefixComboBox->setDisabled(true);
    } else {
        m_prefixTypeComboBox->setCurrentIndex(Prefix::StorageType::Shared);
        m_prefixComboBox->setPlaceholderText(QString());
        m_prefixComboBox->setCurrentText(prefixName);
        m_prefixComboBox->setEnabled(true);
    }

    m_prefixSettingsAction->setEnabled(prefixIsValid);
    m_prefixToolsMenu->setEnabled(prefixIsValid);
    m_prefixOpenAction->setEnabled(prefixIsValid);

    onPrefixPlatformChanged();
}

void SingleModeWindow::onPrefixPlatformChanged()
{
    if (m_runItem->platformType() == PrefixSettings::Wine) {
        const QString winePath = m_runItem->prefixSettings()->getWinePath();
        m_ctComboBox->setPlaceholderText(QStringLiteral("Wine (%1)").arg(winePath.isEmpty() ? AppSettings::systemWinePath() : winePath));
        m_ctComboBox->setCurrentIndex(-1);
        m_ctComboBox->setDisabled(true);
    } else {
        m_ctComboBox->setPlaceholderText(tr("Install a new one →"));
        m_ctComboBox->setEnabled(true);

        // Auto-select proton for prefix
        m_runItem->setPreferredProton();
    }
}

void SingleModeWindow::onProtonChanged(const Proton& proton)
{
    int index = PROTON_MODEL->indexOfPath(proton.path());
    m_ctComboBox->setCurrentIndex(index);
}

void SingleModeWindow::onRunTriggered()
{
    m_taskId = RUN_MANAGER->startExe(*m_runItem);
}

void SingleModeWindow::onStopTriggered()
{
    RUN_MANAGER->stop(m_taskId);
}

void SingleModeWindow::onProcessStarted(const QUuid& taskId, const QString& taskName, quint64 processId)
{
    if (m_taskId != taskId) {
        return;
    }

    m_runStopButton->setDefaultAction(m_stopAction);

    if (APP_SETTINGS->getHideAfterRun()) {
        hide();
    }
}

void SingleModeWindow::onProcessFinished(const QUuid& taskId)
{
    if (m_taskId != taskId) {
        return;
    }

    m_runStopButton->setDefaultAction(m_runAction);
    show();
}

void SingleModeWindow::onRunError(const QUuid& taskId, kisel::RunManager::RunError error, const QString& errorText)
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
            onProtonListClicked();
        }
        break;
    }
    case RunManager::RunError::UmuNotFound:
        QMessageBox::critical(this, errorTitle, tr("\"umu-run\" not found"));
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

void SingleModeWindow::onBrowseExePath()
{
    QFileInfo exeFileInfo = ExecutableFile::getExecutableFileInfo(this, m_lastExeSearchPath);
    if (exeFileInfo.exists()) {
        m_lastExeSearchPath = exeFileInfo.dir().path();
        m_runItem->setExecutablePath(exeFileInfo.absoluteFilePath());
    }
}

void SingleModeWindow::onClearExePathTriggered()
{
    m_runItem->setExecutablePath(QString());
}

void SingleModeWindow::onCreateShortcutClicked()
{
    auto* createShortcutsDialog = new CreateShortcutsDialog(*m_runItem, this);
    if (createShortcutsDialog->exec() == QDialog::Accepted) {
        const auto& shortcut = createShortcutsDialog->shortcut();
        m_runItem->setPrefixPath(shortcut.prefixPath());
    }
    createShortcutsDialog->deleteLater();
}

void SingleModeWindow::onPrefixTypeActivated(int index)
{
    m_runItem->setPrefixByType(static_cast<Prefix::StorageType>(index));
}

void SingleModeWindow::onPrefixActivated(int index)
{
    m_runItem->setPrefixPath(PREFIX_MODEL->pathAtRow(index));
}

void SingleModeWindow::onPrefixConfigureTriggered()
{
    auto* prefixSettingsDialog = new PrefixSettingsDialog(m_runItem->prefix(), this);
    prefixSettingsDialog->exec();
    onPrefixPlatformChanged();
}

void SingleModeWindow::onPrefixComponentsTriggered()
{
    if (APP_SETTINGS->winetricksPath().isEmpty()) {
        QMessageBox::critical(this, tr("Opening error"),
            tr("\"winetricks\" not found! Please install this package to open this window"));
        return;
    }

    auto* prefixComponentsDialog = new PrefixComponentsDialog(m_runItem->prefixPath(), this);
    prefixComponentsDialog->exec();
}

void SingleModeWindow::onPrefixListTriggered()
{
    auto* prefixListWidget = new PrefixListWidget();
    prefixListWidget->show();
}

void SingleModeWindow::onProtonActivated(int index)
{
    m_runItem->setProtonPath(PROTON_MODEL->pathAtRow(index));
}

void SingleModeWindow::onProtonInstalled()
{
    // Assign after installing the first compatibility tool
    if (m_ctComboBox->currentIndex() == -1 && PROTON_MODEL->rowCount() > 0) {
        m_runItem->setProtonPath(PROTON_MODEL->pathAtRow(0));
    }
}

void SingleModeWindow::onProtonListClicked()
{
    auto* protonListWidget = new ProtonListWidget();
    protonListWidget->resize(400, protonListWidget->height());
    protonListWidget->show();
}

void SingleModeWindow::onLibraryModeTriggered()
{
    auto* libraryWindow = new LibraryWindow(m_runItem);
    libraryWindow->show();
    close();
}

void SingleModeWindow::onAppSettingsClicked()
{
    auto* appSettingsWindow = new AppSettingsDialog(this);
    appSettingsWindow->exec();
    onPrefixPlatformChanged();
}

void SingleModeWindow::onAboutAppClicked()
{
    auto* aboutAppDialog = new AboutAppDialog(this);
    aboutAppDialog->exec();
}
