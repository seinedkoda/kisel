#include "app_settings_dialog.hpp"

#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QStackedWidget>

#include "ui/lists/shortcuts_list_widget.hpp"
#include "ui/pages/appsettings/app_general_settings_page.hpp"
#include "ui/pages/appsettings/app_prefixes_settings_page.hpp"
#include "ui/pages/commonsettings/compatibility_settings_page.hpp"
#include "ui/pages/commonsettings/platform_settings_page.hpp"
#include "ui/pages/commonsettings/run_settings_page.hpp"
#include "ui/pages/commonsettings/services_settings_page.hpp"

using namespace Qt::StringLiterals;
using namespace kisel;

AppSettingsDialog::AppSettingsDialog(QWidget* parent)
    : QDialog(parent)
{
    setWindowTitle(tr("Global settings"));
    setAttribute(Qt::WA_DeleteOnClose);

    auto* layout = new QVBoxLayout(this);

    auto* titleLabel = new QLabel(tr("<h3>Global settings</h3>"));
    layout->addWidget(titleLabel);

    auto* helpLabel = new QLabel(tr("<i>Hover over the option to learn more</i>"), this);
    helpLabel->setWordWrap(true);
    layout->addWidget(helpLabel);

    auto* contentWidget = new QWidget(this);
    layout->addWidget(contentWidget);

    auto* contentLayout = new QHBoxLayout(contentWidget);
    contentLayout->setContentsMargins(0, 0, 0, 0);

    auto* pageListView = new QListWidget(this);
    contentLayout->addWidget(pageListView, Qt::AlignLeft);

    auto* stackedPages = new QStackedWidget(this);
    connect(pageListView, &QListWidget::currentRowChanged, this, [stackedPages](int index) {
        stackedPages->setCurrentIndex(index);
    });
    contentLayout->addWidget(stackedPages);

    auto* generalPage = new AppSettingsGeneralPage(this);
    new QListWidgetItem(QIcon::fromTheme("user-home-symbolic"), tr("General"), pageListView);
    stackedPages->addWidget(generalPage);

    auto* prefixesPage = new AppPrefixesSettingsPage(APP_SETTINGS, this);
    new QListWidgetItem(QIcon::fromTheme("drive-harddisk-symbolic"), tr("Prefixes"), pageListView);
    stackedPages->addWidget(prefixesPage);

    auto* shortcutsPage = new ShortcutsListWidget(this);
    shortcutsPage->layout()->setContentsMargins(0, 0, 0, 0);
    new QListWidgetItem(QIcon::fromTheme("link"), tr("Shortcuts"), pageListView);
    stackedPages->addWidget(shortcutsPage);

    auto* runSettingsPage = new RunSettingsPage(APP_SETTINGS, this);
    runSettingsPage->layout()->setContentsMargins(0, 0, 0, 0);
    new QListWidgetItem(QIcon::fromTheme("media-playback-start"), tr("Launch"), pageListView);
    stackedPages->addWidget(runSettingsPage);

    auto* platformPage = new PlatformSettingsPage(APP_SETTINGS, this);
    platformPage->layout()->setContentsMargins(0, 0, 0, 0);
    new QListWidgetItem(QIcon::fromTheme("computer-symbolic"), tr("Platform"), pageListView);
    stackedPages->addWidget(platformPage);

    auto* ctPage = new CompatibilitySettingsPage(*APP_SETTINGS, this);
    new QListWidgetItem(QIcon::fromTheme("tools-wizard"), tr("Compatibility"), pageListView);
    stackedPages->addWidget(ctPage);

    auto* servicesPage = new ServicesSettingsPage(*APP_SETTINGS, this);
    new QListWidgetItem(QIcon::fromTheme("flag"), tr("Services"), pageListView);
    stackedPages->addWidget(servicesPage);

    pageListView->setCurrentRow(0);
    pageListView->setFixedWidth(pageListView->sizeHintForColumn(0) + 6);

    // Make the window square
    layout->activate();
    QSize size = sizeHint();
    int side = qMax(size.width(), size.height());
    resize(side, side);
}
