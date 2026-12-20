#include "platform_settings_page.hpp"

#include <QButtonGroup>
#include <QCheckBox>
#include <QClipboard>
#include <QComboBox>
#include <QFileDialog>
#include <QGuiApplication>
#include <QLabel>
#include <QProcess>
#include <QToolButton>
#include <QVBoxLayout>

#include "core/settings/app_settings.hpp"
#include "ui/primitives/line.hpp"

using namespace Qt::StringLiterals;
using namespace kisel;

PlatformSettingsPage::PlatformSettingsPage(BaseSettings* settings, QWidget* parent)
    : QWidget(parent)
    , m_settings(settings)
    , m_isGlobalSettings(settings == APP_SETTINGS)
    , m_tabWidget(new QTabWidget(this))
    , m_steamFlatpakWarningLabel(
          new QLabel(tr("The Flatpak version of the program is being used,"
                        "compatibility with Steam is not guaranteed!"),
              this))
    , m_systemWinePathButton(new QRadioButton(tr("System Wine"), this))
    , m_customWinePathButton(new QRadioButton(tr("Custom"), this))
    , m_customWinePathEdit(new QLineEdit(m_settings->getWinePath(), this))
    , m_browseCustomWinePathButton(new QToolButton(this))
{
    auto* layout = new QVBoxLayout(this);

    auto* platformWidget = new QWidget(this);
    layout->addWidget(platformWidget);

    auto* platformLayout = new QHBoxLayout(platformWidget);
    platformLayout->setContentsMargins(0, 0, 0, 0);

    auto* platformLabel = new QLabel(tr("Platform"), this);
    platformLayout->addWidget(platformLabel);

    auto* platformComboBox = new QComboBox(this);
    platformComboBox->addItems({ "UMU"_L1, "Steam"_L1, "Wine"_L1 });
    platformComboBox->setCurrentIndex(m_settings->getPlatformType());
    platformLayout->addWidget(platformComboBox);
    connect(platformComboBox, &QComboBox::activated, this, [this](int index) {
        m_settings->setPlatformType(index);
        m_steamFlatpakWarningLabel->setVisible(index == BaseSettings::Steam && APP_SETTINGS->isFlatpak());
        m_tabWidget->setCurrentIndex(index);
    });

    m_steamFlatpakWarningLabel->setWordWrap(true);
    QPalette steamFlatpakWarningPalette = m_steamFlatpakWarningLabel->palette();
    steamFlatpakWarningPalette.setColor(QPalette::WindowText, Qt::yellow);
    m_steamFlatpakWarningLabel->setPalette(steamFlatpakWarningPalette);
    layout->addWidget(m_steamFlatpakWarningLabel);
    m_steamFlatpakWarningLabel->setVisible(platformComboBox->currentIndex() == BaseSettings::Steam && APP_SETTINGS->isFlatpak());

    layout->addWidget(new Line(this));

    layout->addWidget(m_tabWidget);

    auto* umuWidget = new QWidget(this);
    m_tabWidget->addTab(umuWidget, "UMU");

    auto* umuLayout = new QVBoxLayout(umuWidget);
    umuLayout->setAlignment(Qt::AlignTop);

    if (m_isGlobalSettings) {
        auto* umuLocationWidget = new QWidget(umuWidget);
        umuLayout->addWidget(umuLocationWidget);

        auto* umuLocationLayout = new QHBoxLayout(umuLocationWidget);
        umuLocationLayout->setContentsMargins(0, 0, 0, 0);

        auto* umuLocationLabel = new QLabel(tr("UMU Location"), this);
        umuLocationLayout->addWidget(umuLocationLabel);

        auto* umuLocationComboBox = new QComboBox(this);
        if (APP_SETTINGS->isFlatpak()) {
            umuLocationComboBox->addItem(tr("Built-in (Flatpak)"), false);
            umuLocationComboBox->setDisabled(true);
        } else {
            umuLocationComboBox->addItem(tr("Built-in"), false);
            umuLocationComboBox->addItem(tr("System"), true);
            umuLocationComboBox->setCurrentIndex(APP_SETTINGS->getUseSystemUMU() ? 1 : 0);
            connect(umuLocationComboBox, &QComboBox::activated, this, [umuLocationComboBox] {
                APP_SETTINGS->setUseSystemUMU(umuLocationComboBox->currentData().toBool());
            });
        }
        umuLocationLayout->addWidget(umuLocationComboBox);

        auto* runtimeAutoUpdateCheckBox = new QCheckBox(tr("Runtime auto-update"), this);
        runtimeAutoUpdateCheckBox->setChecked(APP_SETTINGS->getRuntimeAutoUpdate());
        connect(runtimeAutoUpdateCheckBox, &QCheckBox::clicked, this, [](bool checked) {
            APP_SETTINGS->setRuntimeAutoUpdate(checked);
        });
        umuLayout->addWidget(runtimeAutoUpdateCheckBox);
    }

    auto* steamEnvCheckBox = new QCheckBox(tr("Steam Environment"), this);
    steamEnvCheckBox->setToolTip(tr("Using the Steam environment for better compatibility with some games"));
    steamEnvCheckBox->setChecked(m_settings->getSteamEnvEnabled());
    connect(steamEnvCheckBox, &QCheckBox::clicked, this, [this](bool checked) {
        m_settings->setSteamEnvEnabled(checked);
    });
    umuLayout->addWidget(steamEnvCheckBox);

    if (!m_isGlobalSettings) {
        umuLayout->addWidget(new Line(this));

        auto* openOnlineDB = new QLabel(tr("<a href=https://umu.openwinecomponents.org>Online database</a>"), this);
        openOnlineDB->setToolTip(tr("Database for finding game fixes\n(https://umu.openwinecomponents.org)"));
        openOnlineDB->setOpenExternalLinks(true);
        umuLayout->addWidget(openOnlineDB);

        auto* gameIdLabel = new QLabel(tr("Game ID"), this);
        umuLayout->addWidget(gameIdLabel);

        auto* gameIdEdit = new QLineEdit(this);
        gameIdEdit->setPlaceholderText("umu-default");
        gameIdEdit->setToolTip(tr("Determines the umu-id from the umu databases for games requiring fixes"));
        gameIdEdit->setText(m_settings->getGameId());
        umuLayout->addWidget(gameIdEdit);

        connect(gameIdEdit, &QLineEdit::textEdited, this, [this](const QString& text) {
            m_settings->setGameId(text);
        });

        auto* storeLabel = new QLabel(tr("Store"), this);
        umuLayout->addWidget(storeLabel);

        auto* storeWidget = new QWidget(this);
        umuLayout->addWidget(storeWidget);

        auto* storeLayout = new QHBoxLayout(storeWidget);
        storeLayout->setContentsMargins(0, 0, 0, 0);

        auto* storeComboBox = new QComboBox(this);
        storeComboBox->setPlaceholderText(tr("None (Steam)"));
        storeComboBox->setToolTip(tr("Determines which store to use to search for UMU fixes"));
        storeComboBox->addItems(storeList());
        storeComboBox->setCurrentText(m_settings->getStore());
        storeLayout->addWidget(storeComboBox);

        connect(storeComboBox, &QComboBox::currentIndexChanged, this, [this, storeComboBox] {
            m_settings->setStore(storeComboBox->currentText());
        });

        auto* clearStoreButton = new QToolButton(this);
        clearStoreButton->setIcon(QIcon::fromTheme("edit-clear"));
        connect(clearStoreButton, &QToolButton::clicked, this, [storeComboBox] {
            storeComboBox->setCurrentIndex(-1);
        });
        storeLayout->addWidget(clearStoreButton);
    }

    auto* steamWidget = new QWidget(this);
    m_tabWidget->addTab(steamWidget, "Steam");

    auto* steamLayout = new QVBoxLayout(steamWidget);
    steamLayout->setAlignment(Qt::AlignTop);

    auto* steamOverlayCheckBox = new QCheckBox(tr("Steam Overlay"));
    steamOverlayCheckBox->setChecked(m_settings->getSteamOverlayEnabled());
    steamLayout->addWidget(steamOverlayCheckBox);
    connect(steamOverlayCheckBox, &QCheckBox::clicked, this, [this](bool checked) {
        m_settings->setSteamOverlayEnabled(checked);
    });

    auto* onlineFixCheckBox = new QCheckBox(tr("Enable OnlineFix"));
    onlineFixCheckBox->setChecked(m_settings->getOnlineFixEnabled());
    steamLayout->addWidget(onlineFixCheckBox);
    connect(onlineFixCheckBox, &QCheckBox::clicked, this, [this](bool checked) {
        m_settings->setOnlineFixEnabled(checked);
    });

    if (APP_SETTINGS->isFlatpak()) {
        steamLayout->addWidget(new Line(this));

        QPalette dangerPalette = palette();
        dangerPalette.setColor(QPalette::WindowText, Qt::red);

        auto* disableProtonSandboxCheckBox = new QCheckBox(tr("Disable sandbox for Proton (DANGEROUS!!!)"), this);
        disableProtonSandboxCheckBox->setToolTip(tr("Allows running Proton outside the sandbox"));
        disableProtonSandboxCheckBox->setChecked(m_settings->getDisableProtonSandbox());
        disableProtonSandboxCheckBox->setPalette(dangerPalette);
        steamLayout->addWidget(disableProtonSandboxCheckBox);
        connect(disableProtonSandboxCheckBox, &QCheckBox::clicked, this, [this](bool checked) {
            m_settings->setDisableProtonSandbox(checked);
        });

        if (!hasHostSpawnPermission()) {
            auto* flatpakPermissionLabel = new QLabel(tr("Permission is required, run the command below once:"), this);
            flatpakPermissionLabel->setWordWrap(true);
            flatpakPermissionLabel->setPalette(dangerPalette);
            steamLayout->addWidget(flatpakPermissionLabel);

            auto* flatpakPermissionWidget = new QWidget(this);
            steamLayout->addWidget(flatpakPermissionWidget);

            auto* flatpakPermissionLayout = new QHBoxLayout(flatpakPermissionWidget);
            flatpakPermissionLayout->setContentsMargins(0, 0, 0, 0);

            auto* flatpakPermissionTextLine = new QLineEdit("flatpak override --user --talk-name=org.freedesktop.Flatpak io.github.seinedkoda.kisel"_L1, this);
            flatpakPermissionTextLine->setCursorPosition(0);
            flatpakPermissionTextLine->setReadOnly(true);
            flatpakPermissionTextLine->setPalette(dangerPalette);
            flatpakPermissionLayout->addWidget(flatpakPermissionTextLine);

            auto* commandCopyButton = new QToolButton(this);
            commandCopyButton->setIcon(QIcon::fromTheme("edit-copy"));
            commandCopyButton->setToolTip(tr("Copy command"));
            connect(commandCopyButton, &QToolButton::clicked, this, [flatpakPermissionTextLine] {
                QGuiApplication::clipboard()->setText(flatpakPermissionTextLine->text());
            });
            flatpakPermissionLayout->addWidget(commandCopyButton);
        }
    }

    auto* wineWidget = new QWidget(this);
    m_tabWidget->addTab(wineWidget, "Wine");

    auto* wineLayout = new QVBoxLayout(wineWidget);
    wineLayout->setAlignment(Qt::AlignTop);

    auto* winePathButtonGroup = new QButtonGroup(this);

    if (m_settings->getWinePath().isEmpty()) {
        m_systemWinePathButton->setChecked(true);
        m_customWinePathEdit->setDisabled(true);
        m_browseCustomWinePathButton->setDisabled(true);
    } else {
        m_customWinePathButton->setChecked(true);
    }

    winePathButtonGroup->addButton(m_systemWinePathButton, 0);
    wineLayout->addWidget(m_systemWinePathButton);
    connect(m_systemWinePathButton, &QRadioButton::toggled, this, &PlatformSettingsPage::onRadioWinePathToggled);

    auto* customWineLayout = new QHBoxLayout;
    wineLayout->addLayout(customWineLayout);

    winePathButtonGroup->addButton(m_customWinePathButton, 1);
    customWineLayout->addWidget(m_customWinePathButton);
    connect(m_customWinePathButton, &QRadioButton::toggled, this, &PlatformSettingsPage::onRadioWinePathToggled);

    m_customWinePathEdit->setPlaceholderText(AppSettings::systemWinePath());
    customWineLayout->addWidget(m_customWinePathEdit);
    connect(m_customWinePathEdit, &QLineEdit::textEdited, this, [this](const QString& text) {
        m_settings->setWinePath(text);
    });

    m_browseCustomWinePathButton->setIcon(QIcon::fromTheme("document-open"));
    customWineLayout->addWidget(m_browseCustomWinePathButton);
    connect(m_browseCustomWinePathButton, &QToolButton::clicked, this, [this] {
        const QString winePath = QFileDialog::getOpenFileName(
            this, tr("Choose a path"), AppSettings::systemWinePath());
        if (!winePath.isEmpty()) {
            m_customWinePathEdit->setText(winePath);
            m_settings->setWinePath(winePath);
        }
    });

    m_tabWidget->setCurrentIndex(platformComboBox->currentIndex());
}

void PlatformSettingsPage::onRadioWinePathToggled()
{
    const bool useSystemWine = m_systemWinePathButton->isChecked();
    m_settings->setUseSystemWine(useSystemWine);
    m_customWinePathEdit->setDisabled(useSystemWine);
    m_browseCustomWinePathButton->setDisabled(useSystemWine);
}

const QStringList& PlatformSettingsPage::storeList()
{
    static const QStringList list {
        "Amazon"_L1,
        "BattleNET"_L1,
        "EA"_L1,
        "EGS"_L1,
        "GOG"_L1,
        "Humble"_L1,
        "ItchIO"_L1,
        "Ubisoft"_L1,
        "ZoomPlatform"_L1,
    };

    return list;
}

bool PlatformSettingsPage::hasHostSpawnPermission()
{
    QProcess process;
    process.start("flatpak-spawn"_L1, { "--host"_L1, "true"_L1 });

    if (!process.waitForFinished(3000)) {
        process.kill();
        return false;
    }

    return process.exitCode() == 0 && process.exitStatus() == QProcess::NormalExit;
}