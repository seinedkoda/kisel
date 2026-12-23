#include "app_prefixes_settings_page.hpp"

#include <QCheckBox>
#include <QComboBox>
#include <QFileDialog>
#include <QLabel>
#include <QVBoxLayout>

#include "core/appsystem/app_system.hpp"
#include "core/settings/app_settings.hpp"
#include "ui/lists/prefix_list_widget.hpp"
#include "ui/primitives/line.hpp"

using namespace kisel;

AppPrefixesSettingsPage::AppPrefixesSettingsPage(AppSettings* settings, QWidget* parent)
    : QWidget(parent)
    , m_settings(settings)
    , m_sharedPrefixesDirLineEdit(new QLineEdit(this))
    , m_sharedPrefixesDirSelectButton(new QToolButton(this))
    , m_sharedPrefixesDirResetButton(new QToolButton(this))
    , m_browsePrefixPathButton(new QToolButton(this))
    , m_customPrefixEdit(new QLineEdit(m_settings->getCustomPrefixPath(), this))
{
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);

    auto* tabWidget = new QTabWidget(this);
    layout->addWidget(tabWidget);

    auto* generalSettingsWidget = new QWidget(this);
    tabWidget->addTab(generalSettingsWidget, tr("General"));

    auto* generalSettingsLayout = new QVBoxLayout(generalSettingsWidget);
    generalSettingsLayout->setAlignment(Qt::AlignTop);

    auto* defaultPrefixTypeLabel = new QLabel(tr("Default prefix type"), this);
    generalSettingsLayout->addWidget(defaultPrefixTypeLabel);

    auto* prefixTypeComboBox = new QComboBox(this);
    prefixTypeComboBox->addItems({ tr("Shared"), tr("Individual"), tr("Portable"), tr("Custom") });
    prefixTypeComboBox->setCurrentIndex(m_settings->getDefaultPrefixType());
    generalSettingsLayout->addWidget(prefixTypeComboBox);

    bool isCustomPrefix = (m_settings->getDefaultPrefixType() == AppSettings::PrefixType::Custom);

    auto* customPrefixWidget = new QWidget(this);
    generalSettingsLayout->addWidget(customPrefixWidget);

    auto* customPrefixLayout = new QHBoxLayout(customPrefixWidget);
    customPrefixLayout->setContentsMargins(0, 0, 0, 0);

    m_browsePrefixPathButton->setIcon(QIcon::fromTheme("document-open"));
    m_browsePrefixPathButton->setToolTip(tr("Select path to prefix"));
    customPrefixLayout->addWidget(m_browsePrefixPathButton);
    m_browsePrefixPathButton->setVisible(isCustomPrefix);
    connect(m_browsePrefixPathButton, &QToolButton::clicked, this, &AppPrefixesSettingsPage::onBrowsePrefixPath);

    m_customPrefixEdit->setPlaceholderText(tr("Path to the prefix"));
    m_customPrefixEdit->setDisabled(true);
    customPrefixLayout->addWidget(m_customPrefixEdit);
    m_customPrefixEdit->setVisible(isCustomPrefix);

    connect(prefixTypeComboBox, &QComboBox::activated, this, [this](int type) {
        m_settings->setDefaultPrefixType(static_cast<AppSettings::PrefixType>(type));
        bool isCustomPrefix = (type == AppSettings::PrefixType::Custom);
        m_browsePrefixPathButton->setVisible(isCustomPrefix);
        m_customPrefixEdit->setVisible(isCustomPrefix);
    });

    generalSettingsLayout->addWidget(new Line(this));

    auto* sharedPrefixesDirLabel = new QLabel(tr("Directory for shared prefixes"), this);
    generalSettingsLayout->addWidget(sharedPrefixesDirLabel);

    auto* sharedPrefixesDirWidget = new QWidget(this);
    generalSettingsLayout->addWidget(sharedPrefixesDirWidget);

    auto* sharedPrefixesDirLayout = new QHBoxLayout(sharedPrefixesDirWidget);
    sharedPrefixesDirLayout->setContentsMargins(0, 0, 0, 0);

    m_sharedPrefixesDirLineEdit->setText(m_settings->getPrefixesPath());
    m_sharedPrefixesDirLineEdit->setDisabled(true);
    sharedPrefixesDirLayout->addWidget(m_sharedPrefixesDirLineEdit);

    m_sharedPrefixesDirSelectButton->setIcon(QIcon::fromTheme("document-open"));
    m_sharedPrefixesDirSelectButton->setToolTip(tr("Select a new path for prefixes"));
    connect(m_sharedPrefixesDirSelectButton, &QToolButton::clicked, this, &AppPrefixesSettingsPage::onPrefixesDirSelectClicked);
    sharedPrefixesDirLayout->addWidget(m_sharedPrefixesDirSelectButton);

    m_sharedPrefixesDirResetButton->setIcon(QIcon::fromTheme("document-revert"));
    m_sharedPrefixesDirResetButton->setToolTip(tr("Restore the original path to prefixes"));
    m_sharedPrefixesDirResetButton->setDisabled(m_settings->getPrefixesPath() == AppSettings::appPrefixesDir());
    connect(m_sharedPrefixesDirResetButton, &QToolButton::clicked, this, &AppPrefixesSettingsPage::onPrefixesDirResetClicked);
    sharedPrefixesDirLayout->addWidget(m_sharedPrefixesDirResetButton);

    auto* defaultPrefixLabel = new QLabel(tr("Default shared prefix"), this);
    generalSettingsLayout->addWidget(defaultPrefixLabel);

    auto* sharedPrefixComboBox = new QComboBox(this);
    sharedPrefixComboBox->setModel(PREFIX_MODEL);
    sharedPrefixComboBox->setCurrentText(m_settings->getDefaultSharedPrefixName());
    connect(sharedPrefixComboBox, &QComboBox::currentTextChanged, this, [this](const QString& name) {
        m_settings->setDefaultSharedPrefixName(name);
    });
    generalSettingsLayout->addWidget(sharedPrefixComboBox);

    auto* prefixListWidget = new PrefixListWidget(this);
    tabWidget->addTab(prefixListWidget, tr("Prefixes"));
}

void AppPrefixesSettingsPage::onPrefixesDirSelectClicked()
{
    const QString dirPath = QFileDialog::getExistingDirectory(
        this,
        tr("Select directory"),
        m_settings->getPrefixesPath(),
        QFileDialog::ShowDirsOnly);
    if (!dirPath.isEmpty()) {
        m_settings->setPrefixesPath(dirPath);
        m_sharedPrefixesDirLineEdit->setText(dirPath);
        m_sharedPrefixesDirResetButton->setDisabled(dirPath == AppSettings::appPrefixesDir());
        PREFIX_MODEL->reload();
    }
}

void AppPrefixesSettingsPage::onPrefixesDirResetClicked()
{
    m_settings->resetPrefixesPath();
    m_sharedPrefixesDirLineEdit->setText(m_settings->getPrefixesPath());
    m_sharedPrefixesDirResetButton->setDisabled(true);
    PREFIX_MODEL->reload();
}

void AppPrefixesSettingsPage::onBrowsePrefixPath()
{
    const QString prefixPath = QFileDialog::getExistingDirectory(
        this,
        tr("Select prefix directory"),
        QDir::homePath(),
        QFileDialog::ShowDirsOnly);
    if (!prefixPath.isEmpty()) {
        m_settings->setCustomPrefixPath(prefixPath);
        m_customPrefixEdit->setText(prefixPath);
    }
}