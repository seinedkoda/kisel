#include "app_general_settings_page.hpp"

#include <QCheckBox>
#include <QComboBox>
#include <QDesktopServices>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QStyleFactory>

#include "core/settings/app_settings.hpp"
#include "ui/primitives/line.hpp"

using namespace Qt::StringLiterals;
using namespace kisel;

AppSettingsGeneralPage::AppSettingsGeneralPage(QWidget* parent)
    : QWidget(parent)
    , m_logFilePath(APP_SETTINGS->logFilePath())
    , m_openLogFileButton(new QPushButton(QIcon::fromTheme("document-open-recent"), tr("Open log file"), this))
    , m_deleteLogFileButton(new QToolButton(this))
    , m_styleComboBox(new QComboBox(this))
{
    auto* layout = new QVBoxLayout(this);
    layout->setAlignment(Qt::AlignTop);

    auto* languageLabel = new QLabel(tr("Language"), this);
    layout->addWidget(languageLabel);

    auto* languageComboBox = new QComboBox(this);
    languageComboBox->addItems(APP_SETTINGS->languagesList());
    languageComboBox->setCurrentText(APP_SETTINGS->language());
    connect(languageComboBox, &QComboBox::currentTextChanged, this, [](const QString& languageName) {
        APP_SETTINGS->setLanguage(languageName);
    });
    layout->addWidget(languageComboBox);

    auto* styleLabel = new QLabel(tr("Style"), this);
    layout->addWidget(styleLabel);

    setupStyleItems();
    layout->addWidget(m_styleComboBox);
    connect(m_styleComboBox, &QComboBox::textActivated, this, [](const QString& styleName) {
        APP_SETTINGS->setStyleName(styleName);
    });

    auto* iconThemeTypeLabel = new QLabel(tr("Icon theme"), this);
    layout->addWidget(iconThemeTypeLabel);

    auto* iconThemeTypeComboBox = new QComboBox(this);
    iconThemeTypeComboBox->addItems({ tr("System"), "Kisel-Papirus-Light"_L1, "Kisel-Papirus-Dark"_L1 });
    iconThemeTypeComboBox->setCurrentIndex(APP_SETTINGS->getIconThemeType());
    connect(iconThemeTypeComboBox, &QComboBox::currentIndexChanged, this, [](int index) {
        APP_SETTINGS->setIconThemeType(index);
    });
    layout->addWidget(iconThemeTypeComboBox);

    auto* libraryModeCheckBox = new QCheckBox(tr("Launch in library mode"), this);
    libraryModeCheckBox->setToolTip(tr("Launch the application in library mode"));
    libraryModeCheckBox->setChecked(APP_SETTINGS->getLibraryModeEnabled());
    connect(libraryModeCheckBox, &QCheckBox::clicked, this, [](bool checked) {
        APP_SETTINGS->setLibraryModeEnabled(checked);
    });
    layout->addWidget(libraryModeCheckBox);

    auto* instantRunCheckBox = new QCheckBox(tr("Instant run"), this);
    instantRunCheckBox->setToolTip(tr("Instantly run an executable file in the preferred prefix if a path is specified at startup\n"
                                      "Priority:\n"
                                      "1. Existing individual prefix\n"
                                      "2. Existing portable prefix\n"
                                      "3. Prefix containing the executable file\n"
                                      "4. Default prefix type from settings"));
    instantRunCheckBox->setChecked(APP_SETTINGS->getInstantRunEnabled());
    connect(instantRunCheckBox, &QCheckBox::clicked, this, [](bool checked) {
        APP_SETTINGS->setInstantRunEnabled(checked);
    });
    layout->addWidget(instantRunCheckBox);

    auto* hideAfterRunCheckBox = new QCheckBox(tr("Hide after run"), this);
    hideAfterRunCheckBox->setChecked(APP_SETTINGS->getHideAfterRun());
    connect(hideAfterRunCheckBox, &QCheckBox::clicked, this, [](bool checked) {
        APP_SETTINGS->setHideAfterRun(checked);
    });
    layout->addWidget(hideAfterRunCheckBox);

    layout->addWidget(new Line(this));

    auto* loggingCheckBox = new QCheckBox(tr("Logging"), this);
    loggingCheckBox->setChecked(APP_SETTINGS->getLoggingEnabled());
    layout->addWidget(loggingCheckBox);
    connect(loggingCheckBox, &QCheckBox::clicked, this, [this](bool checked) {
        APP_SETTINGS->setLoggingEnabled(checked);
        m_openLogFileButton->setEnabled(checked);
        m_deleteLogFileButton->setEnabled(QFileInfo::exists(m_logFilePath));
    });

    auto* loggingActionWidget = new QWidget(this);
    layout->addWidget(loggingActionWidget);

    auto* logginActionLayout = new QHBoxLayout(loggingActionWidget);
    logginActionLayout->setContentsMargins(0, 0, 0, 0);

    m_openLogFileButton->setEnabled(APP_SETTINGS->getLoggingEnabled());
    logginActionLayout->addWidget(m_openLogFileButton);
    connect(m_openLogFileButton, &QPushButton::clicked, this, [this] {
        if (QFileInfo::exists(m_logFilePath)) {
            QDesktopServices::openUrl(QUrl::fromLocalFile(m_logFilePath));
        } else {
            QMessageBox::critical(this, tr("Unable to open"), tr("The log file does not exist"));
        }
    });

    logginActionLayout->addWidget(m_deleteLogFileButton);
    m_deleteLogFileButton->setIcon(QIcon::fromTheme("entry-delete"));
    m_deleteLogFileButton->setToolTip(tr("Delete log file"));
    m_deleteLogFileButton->setEnabled(QFileInfo::exists(m_logFilePath));
    connect(m_deleteLogFileButton, &QToolButton::clicked, this, [this] {
        QFile logFile(m_logFilePath);
        if (QFileInfo::exists(m_logFilePath) && !logFile.remove()) {
            QMessageBox::critical(this, tr("Failed to delete the file"), logFile.errorString());
        } else {
            m_deleteLogFileButton->setDisabled(true);
        }
    });
}

void AppSettingsGeneralPage::setupStyleItems()
{
    const QStringList styles = QStyleFactory::keys();
    m_styleComboBox->addItems(styles);

    const QString styleName = APP_SETTINGS->styleName();

    int row = static_cast<int>(styles.indexOf(styleName, 0, Qt::CaseInsensitive));
    if (row >= 0) {
        m_styleComboBox->setCurrentIndex(row);
    }
}
