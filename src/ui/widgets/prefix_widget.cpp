#include "prefix_widget.hpp"

#include <QDesktopServices>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QLabel>
#include <QMenu>
#include <QMessageBox>

#include "core/appsystem/app_system.hpp"
#include "ui/dialogs/prefixes/create_prefix_dialog.hpp"
#include "ui/dialogs/prefixes/prefix_components_dialog.hpp"
#include "ui/dialogs/prefixes/prefix_list_dialog.hpp"
#include "ui/dialogs/settings/prefix_settings_dialog.hpp"

using namespace kisel;

PrefixWidget::PrefixWidget(RunItem* runItem, QWidget* parent)
    : QWidget(parent)
    , m_runItem(runItem)
    , m_prefixPlatform(m_runItem->platformType())
    , m_prefixTypeComboBox(new QComboBox(this))
    , m_createPrefixButton(new QToolButton(this))
    , m_createPrefixSeparator(new Line(this, true))
    , m_prefixSettingsButton(new QToolButton(this))
    , m_prefixComboBox(new QComboBox(this))
    , m_customPrefixPathEdit(new QLineEdit(this))
    , m_browsePrefixPathButton(new QToolButton(this))
{
    connect(m_runItem, &RunItem::prefixChanged, this, &PrefixWidget::onPrefixChanged);

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);

    auto* prefixLabel = new QLabel(tr("Prefix"), this);
    layout->addWidget(prefixLabel);

    m_prefixTypeComboBox->addItems({ tr("Shared"), tr("Individual"), tr("Portable"), tr("Custom") });
    layout->addWidget(m_prefixTypeComboBox);
    connect(m_prefixTypeComboBox, &QComboBox::activated, this, [this](int indexType) {
        m_runItem->setPrefixByType(static_cast<AppSettings::PrefixType>(indexType));
    });

    auto* rowWidget = new QWidget(this);
    layout->addWidget(rowWidget);

    auto* rowLayout = new QHBoxLayout(rowWidget);
    rowLayout->setContentsMargins(0, 0, 0, 0);

    m_createPrefixButton->setIcon(QIcon::fromTheme("list-add.svg"));
    m_createPrefixButton->setToolTip(tr("Create a new prefix"));
    rowLayout->addWidget(m_createPrefixButton);
    connect(m_createPrefixButton, &QToolButton::clicked, this, &PrefixWidget::onCreatePrefixClicked);

    rowLayout->addWidget(m_createPrefixSeparator);

    m_prefixComboBox->setModel(PREFIX_MODEL);
    rowLayout->addWidget(m_prefixComboBox);

    m_browsePrefixPathButton->setIcon(QIcon::fromTheme("document-open"));
    m_browsePrefixPathButton->setToolTip(tr("Select path to prefix"));
    rowLayout->addWidget(m_browsePrefixPathButton);
    connect(m_browsePrefixPathButton, &QToolButton::clicked, this, &PrefixWidget::onBrowsePrefixPath);

    m_customPrefixPathEdit->setPlaceholderText(tr("Path to the prefix"));
    m_customPrefixPathEdit->setText(APP_SETTINGS->getCustomPrefixPath());
    m_customPrefixPathEdit->setDisabled(true);
    rowLayout->addWidget(m_customPrefixPathEdit);

    m_prefixSettingsButton->setIcon(QIcon::fromTheme("configure"));
    m_prefixSettingsButton->setToolTip(tr("Configure"));
    rowLayout->addWidget(m_prefixSettingsButton);
    connect(m_prefixSettingsButton, &QToolButton::clicked, this, &PrefixWidget::onPrefixSettingsClicked);

    auto* prefixMenuButton = new QToolButton(this);
    prefixMenuButton->setToolTip(tr("Open prefix menu"));
    prefixMenuButton->setIcon(QIcon::fromTheme("open-menu-symbolic"));
    prefixMenuButton->setPopupMode(QToolButton::InstantPopup);
    rowLayout->addWidget(prefixMenuButton);

    auto* menu = new QMenu(prefixMenuButton);

    m_prefixRenameAction = menu->addAction(QIcon::fromTheme("edit"), tr("Rename"));
    connect(m_prefixRenameAction, &QAction::triggered, this, &PrefixWidget::onPrefixRenameTriggered);

    m_prefixToolsMenu = menu->addMenu(QIcon::fromTheme("tools"), tr("Tools"));

    QAction* prefixComponentsAction = m_prefixToolsMenu->addAction(QIcon::fromTheme("plugins"), tr("Install components"));
    connect(prefixComponentsAction, &QAction::triggered, this, &PrefixWidget::onPrefixComponentsTriggered);

    auto* winecfgAction = m_prefixToolsMenu->addAction(QIcon::fromTheme("wine-symbolic"), tr("Wine settings"));
    connect(winecfgAction, &QAction::triggered, this, [this] { RUN_MANAGER->startWineCfg(m_runItem->prefixPath()); });

    auto* explorerAction = m_prefixToolsMenu->addAction(QIcon::fromTheme("document-open-folder"), tr("Explorer"));
    connect(explorerAction, &QAction::triggered, this, [this] { RUN_MANAGER->startExplorer(m_runItem->prefixPath()); });

    auto* regeditAction = m_prefixToolsMenu->addAction(QIcon::fromTheme("view-list-text"), tr("Registry"));
    connect(regeditAction, &QAction::triggered, this, [this] { RUN_MANAGER->startRegedit(m_runItem->prefixPath()); });

    auto* uninstallerAction = m_prefixToolsMenu->addAction(QIcon::fromTheme("entry-delete"), tr("Remove programs"));
    connect(uninstallerAction, &QAction::triggered, this, [this] { RUN_MANAGER->startUninstaller(m_runItem->prefixPath()); });

    m_prefixOpenAction = menu->addAction(QIcon::fromTheme("document-open-folder"), tr("Open in files"));
    connect(m_prefixOpenAction, &QAction::triggered, this, [this] { QDesktopServices::openUrl(QUrl::fromLocalFile(m_runItem->prefixPath())); });

    menu->addSeparator();

    auto* openPrefixListAction = menu->addAction(QIcon::fromTheme("view-list-text"), tr("Manage"));
    connect(openPrefixListAction, &QAction::triggered, this, &PrefixWidget::onPrefixListTriggered);

    prefixMenuButton->setMenu(menu);

    onPrefixChanged(m_runItem->prefix());

    connect(m_prefixComboBox, &QComboBox::currentIndexChanged, this, [this](int index) {
        if (index != -1 && m_prefixTypeComboBox->currentIndex() != AppSettings::PrefixType::Custom) {
            m_runItem->setPrefixPath(PREFIX_MODEL->pathAtRow(index));
        }
    });
}

void PrefixWidget::onPrefixChanged(const Prefix& prefix)
{
    const QString prefixName = prefix.name();
    bool prefixIsValid = m_runItem->prefixIsValid();
    bool exeIsValid = m_runItem->exeIsValid();
    AppSettings::PrefixType prefixType = m_runItem->prefixType();
    bool isCustomPrefix = (prefixType == AppSettings::PrefixType::Custom);
    bool isSharedPrefix = (prefixType == AppSettings::PrefixType::Shared);

    switch (prefixType) {
    case AppSettings::PrefixType::Individual: {
        m_prefixComboBox->setCurrentIndex(-1);
        QString placeholderText = exeIsValid ? prefixName : tr("<Select a program>");
        m_prefixComboBox->setPlaceholderText(placeholderText);
        break;
    }
    case AppSettings::PrefixType::Portable: {
        m_prefixComboBox->setCurrentIndex(-1);
        QString placeholderText = exeIsValid ? AppSettings::PortablePrefixName : tr("<Select a program>");
        m_prefixComboBox->setPlaceholderText(placeholderText);
        break;
    }
    case AppSettings::PrefixType::Custom: {
        m_customPrefixPathEdit->setText(APP_SETTINGS->getCustomPrefixPath());
        break;
    }
    default:
        m_prefixComboBox->setCurrentText(prefixName);
        m_prefixComboBox->setPlaceholderText(QString());
    }

    m_prefixTypeComboBox->setCurrentIndex(prefixType);
    m_prefixComboBox->setEnabled(isSharedPrefix);
    m_prefixComboBox->setHidden(isCustomPrefix);
    m_createPrefixButton->setVisible(isSharedPrefix);
    m_createPrefixSeparator->setVisible(isSharedPrefix);
    m_browsePrefixPathButton->setVisible(isCustomPrefix);
    m_customPrefixPathEdit->setVisible(isCustomPrefix);
    m_prefixSettingsButton->setEnabled(prefixIsValid);
    m_prefixRenameAction->setEnabled(isSharedPrefix);
    m_prefixToolsMenu->setEnabled(prefixIsValid);
    m_prefixOpenAction->setEnabled(prefixIsValid);

    auto platform = static_cast<PrefixSettings::Platform>(m_runItem->prefixSettings()->getPlatformType());
    if (platform != m_prefixPlatform) {
        m_prefixPlatform = platform;
        emit prefixPlatformChanged(m_prefixPlatform);
    }
}

void PrefixWidget::onCreatePrefixClicked()
{
    auto* dialog = new CreatePrefixDialog(this);
    if (dialog->exec() == QDialog::Accepted) {
        Prefix* prefix = dialog->createdPrefix();
        if (prefix != nullptr) {
            m_runItem->setPrefixPath(prefix->path());
        }
        dialog->deleteLater();
    }
}

void PrefixWidget::onPrefixSettingsClicked()
{
    auto* prefixSettingsDialog = new PrefixSettingsDialog(m_runItem->prefix(), this);
    prefixSettingsDialog->exec();

    auto platform = m_runItem->platformType();
    if (platform != m_prefixPlatform) {
        m_prefixPlatform = platform;
        emit prefixPlatformChanged(m_prefixPlatform);
    }
}

void PrefixWidget::onPrefixRenameTriggered()
{
    bool ok = false;
    QString newName = QInputDialog::getText(this,
        tr("Rename prefix"), tr("New name:"),
        QLineEdit::Normal,
        m_runItem->prefix().name(), &ok);
    if (ok) {
        QString newPath = PREFIX_MODEL->renamePrefix(PREFIX_MODEL->indexOf(m_runItem->prefix()), newName);
        if (!newPath.isEmpty()) {
            m_runItem->setPrefixPath(newPath);
        }
    }
}

void PrefixWidget::onPrefixComponentsTriggered()
{
    if (APP_SETTINGS->winetricksPath().isEmpty()) {
        QMessageBox::critical(this, tr("Opening error"),
            tr("\"winetricks\" not found! Please install this package to open this window"));
        return;
    }

    auto* prefixComponentsDialog = new PrefixComponentsDialog(m_runItem->prefixPath(), this);
    prefixComponentsDialog->exec();
}

void PrefixWidget::onPrefixListTriggered()
{
    auto* prefixListDialog = new PrefixListDialog(this);
    prefixListDialog->exec();
}

void PrefixWidget::onBrowsePrefixPath()
{
    const QString prefixPath = QFileDialog::getExistingDirectory(
        this,
        tr("Select prefix directory"),
        QDir::homePath(),
        QFileDialog::ShowDirsOnly);
    if (!prefixPath.isEmpty()) {
        m_runItem->setPrefixPath(prefixPath);
        m_customPrefixPathEdit->setText(prefixPath);
    }
}
