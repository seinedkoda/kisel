#include "new_proton_dialog.hpp"

#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QVBoxLayout>

#include "core/appsystem/app_system.hpp"
#include "core/settings/app_settings.hpp"

using namespace kisel;

NewProtonDialog::NewProtonDialog(QWidget* parent)
    : QDialog(parent)
    , m_protonSourceComboBox(new QComboBox(this))
    , m_releasesComboBox(new QComboBox(this))
    , m_refreshReleasesButton(new QToolButton(this))
    , m_installationLocationsComboBox(new QComboBox(this))
    , m_addToInstallationButton(new QPushButton(QIcon::fromTheme("browser-download"), tr("Add to installation"), this))
    , m_oldDeviceInfoWidget(new LegacyDeviceInfoWidget(this))
{
    setWindowTitle(tr("Install a new tool"));
    setAttribute(Qt::WA_DeleteOnClose);
    setWindowModality(Qt::ApplicationModal);

    auto* layout = new QVBoxLayout(this);
    layout->setAlignment(Qt::AlignTop);

    auto* protonSourceLabel = new QLabel(tr("Source:"), this);
    layout->addWidget(protonSourceLabel);

    m_protonSourceComboBox->addItems(ProtonInstallationModel::protonSourceMap().keys());
    m_protonSourceComboBox->setPlaceholderText(tr("<No data>"));
    m_protonSourceComboBox->setCurrentText(ProtonInstallationModel::defaultProtonSource());
    layout->addWidget(m_protonSourceComboBox);
    connect(m_protonSourceComboBox, &QComboBox::currentIndexChanged, this, &NewProtonDialog::fetchAvailableReleases);

    layout->addWidget(m_oldDeviceInfoWidget);
    m_oldDeviceInfoWidget->setHidden(true);

    auto* versionLabel = new QLabel(tr("Version:"), this);
    layout->addWidget(versionLabel);

    auto* releasesWidget = new QWidget(this);
    auto* releasesLayout = new QHBoxLayout(releasesWidget);
    releasesLayout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(releasesWidget);

    m_releasesComboBox->setEnabled(false);
    releasesLayout->addWidget(m_releasesComboBox);
    connect(PROTON_INSTALLATION_MODEL, &ProtonInstallationModel::releasesUpdated, this, &NewProtonDialog::onReleasesUpdated);

    m_refreshReleasesButton->setIcon(QIcon::fromTheme("view-refresh"));
    releasesLayout->addWidget(m_refreshReleasesButton);
    connect(m_refreshReleasesButton, &QToolButton::clicked, this, &NewProtonDialog::fetchAvailableReleases);

    auto* installationLocationsLabel = new QLabel(tr("Installation location:"), this);
    layout->addWidget(installationLocationsLabel);
    for (const auto& protonsDir : PROTONS_DIR_LIST) {
        if (protonsDir.absolutePath().startsWith(APP_SETTINGS->steamDataDir().path())) {
            m_installationLocationsComboBox->addItem(QIcon::fromTheme("steam"), protonsDir.path());
        } else {
            m_installationLocationsComboBox->addItem(AppSettings::defaultPixIcon(), protonsDir.path());
        }
    }
    layout->addWidget(m_installationLocationsComboBox);

    layout->addStretch();

    auto* buttonBox = new QDialogButtonBox(QDialogButtonBox::Cancel, this);
    buttonBox->addButton(m_addToInstallationButton, QDialogButtonBox::AcceptRole);
    m_addToInstallationButton->setEnabled(false);

    connect(buttonBox, &QDialogButtonBox::accepted, this, &NewProtonDialog::onInstallClicked);
    connect(buttonBox, &QDialogButtonBox::rejected, this, &QDialog::reject);

    layout->addWidget(buttonBox);

    fetchAvailableReleases();
    adjustSize();
    setFixedSize(size());
}

void NewProtonDialog::fetchAvailableReleases()
{
    m_releasesComboBox->clear();
    m_protonSourceComboBox->setEnabled(false);
    m_releasesComboBox->setEnabled(false);
    m_refreshReleasesButton->setEnabled(false);
    m_addToInstallationButton->setEnabled(false);

    PROTON_INSTALLATION_MODEL->fetchReleases(m_protonSourceComboBox->currentText());
}

void NewProtonDialog::onReleasesUpdated(bool success, const QString& errorText)
{
    m_releasesComboBox->clear();
    if (success) {
        for (const auto& release : PROTON_INSTALLATION_MODEL->releasesList()) {
            if (!release.url.isEmpty() && !release.tagName.isEmpty()) {
                m_releasesComboBox->addItem(release.tagName, release.url);
            }
        }
    }

    const bool listIsEmpty = m_releasesComboBox->count() == 0;
    m_protonSourceComboBox->setEnabled(true);
    m_releasesComboBox->setDisabled(listIsEmpty);
    m_refreshReleasesButton->setEnabled(true);
    m_addToInstallationButton->setDisabled(listIsEmpty || m_installationLocationsComboBox->currentIndex() < 0);
    m_oldDeviceInfoWidget->setHidden(LegacyDeviceInfoWidget::isCompatibleProton(m_protonSourceComboBox->currentText()));

    if (!success) {
        QMessageBox::critical(this, tr("Update error"), tr("Error loading releases: %1").arg(errorText));
    }
}

void NewProtonDialog::onInstallClicked()
{
    const int locationIndex = m_installationLocationsComboBox->currentIndex();
    const QUrl url = m_releasesComboBox->currentData().toUrl();
    const QString tagName = m_releasesComboBox->currentText();
    if (locationIndex < 0 || locationIndex >= AppSettings::protonsDirList().size()
        || url.isEmpty() || tagName.isEmpty()) {
        QMessageBox::warning(this, tr("Error"), tr("Select a version and installation location."));
        return;
    }

    const QString installPath = AppSettings::protonsDirList().at(locationIndex).absoluteFilePath(tagName);
    PROTON_INSTALLATION_MODEL->addToInstallation(url, installPath);
    accept();
}
