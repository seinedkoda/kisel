#include "new_ct_dialog.hpp"

#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QVBoxLayout>

#include "core/appsystem/app_system.hpp"
#include "core/settings/app_settings.hpp"

using namespace kisel;

NewCtDialog::NewCtDialog(QWidget* parent)
    : QDialog(parent)
    , m_ctSourceComboBox(new QComboBox(this))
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

    auto* ctSourceLabel = new QLabel(tr("Source:"), this);
    layout->addWidget(ctSourceLabel);

    m_ctSourceComboBox->addItems(CtInstallationModel::ctSourceMap().keys());
    m_ctSourceComboBox->setPlaceholderText(tr("<No data>"));
    m_ctSourceComboBox->setCurrentText(CtInstallationModel::defaultCtSource());
    layout->addWidget(m_ctSourceComboBox);
    connect(m_ctSourceComboBox, &QComboBox::currentIndexChanged, this, &NewCtDialog::fetchAvailableReleases);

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
    connect(CT_INSTALLATION_MODEL, &CtInstallationModel::releasesUpdated, this, &NewCtDialog::onReleasesUpdated);

    m_refreshReleasesButton->setIcon(QIcon::fromTheme("view-refresh"));
    releasesLayout->addWidget(m_refreshReleasesButton);
    connect(m_refreshReleasesButton, &QToolButton::clicked, this, &NewCtDialog::fetchAvailableReleases);

    auto* installationLocationsLabel = new QLabel(tr("Installation location:"), this);
    layout->addWidget(installationLocationsLabel);
    for (const auto& ctDir : CTS_DIR_LIST) {
        if (ctDir.absolutePath().startsWith(APP_SETTINGS->steamDataDir().path())) {
            m_installationLocationsComboBox->addItem(QIcon::fromTheme("steam"), ctDir.path());
        } else {
            m_installationLocationsComboBox->addItem(AppSettings::defaultPixIcon(), ctDir.path());
        }
    }
    layout->addWidget(m_installationLocationsComboBox);

    layout->addStretch();

    auto* buttonBox = new QDialogButtonBox(QDialogButtonBox::Cancel, this);
    buttonBox->addButton(m_addToInstallationButton, QDialogButtonBox::AcceptRole);
    m_addToInstallationButton->setEnabled(false);

    connect(buttonBox, &QDialogButtonBox::accepted, this, &NewCtDialog::onInstallClicked);
    connect(buttonBox, &QDialogButtonBox::rejected, this, &QDialog::reject);

    layout->addWidget(buttonBox);

    fetchAvailableReleases();
    adjustSize();
    setFixedSize(size());
}

void NewCtDialog::fetchAvailableReleases()
{
    m_releasesComboBox->clear();
    m_ctSourceComboBox->setEnabled(false);
    m_releasesComboBox->setEnabled(false);
    m_refreshReleasesButton->setEnabled(false);
    m_addToInstallationButton->setEnabled(false);

    CT_INSTALLATION_MODEL->fetchReleases(m_ctSourceComboBox->currentText());
}

void NewCtDialog::onReleasesUpdated(bool success, const QString& errorText)
{
    for (const auto& release : CT_INSTALLATION_MODEL->releasesList()) {
        m_releasesComboBox->addItem(release.tagName, release.url);
    }

    bool listIsEmpty = m_releasesComboBox->count() == 0;
    m_ctSourceComboBox->setEnabled(true);
    m_releasesComboBox->setDisabled(listIsEmpty);
    m_refreshReleasesButton->setEnabled(true);
    m_addToInstallationButton->setDisabled(listIsEmpty);
    m_oldDeviceInfoWidget->setHidden(LegacyDeviceInfoWidget::isCompatibleCt(m_ctSourceComboBox->currentText()));

    if (!success) {
        QMessageBox::critical(this, tr("Update error"), tr("Error loading releases: %1").arg(errorText));
    }
}

void NewCtDialog::onInstallClicked()
{
    const QString installPath = AppSettings::ctsDirList().at(m_installationLocationsComboBox->currentIndex()).absoluteFilePath(m_releasesComboBox->currentText());
    CT_INSTALLATION_MODEL->addToInstallation(m_releasesComboBox->currentData().toUrl(), installPath);
    accept();
}
