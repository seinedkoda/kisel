#include "prefix_settings_dialog.hpp"

#include <QLabel>
#include <QListWidget>
#include <QStackedWidget>
#include <QVBoxLayout>

#include "ui/pages/commonsettings/compatibility_settings_page.hpp"
#include "ui/pages/commonsettings/platform_settings_page.hpp"
#include "ui/pages/commonsettings/run_settings_page.hpp"
#include "ui/pages/commonsettings/services_settings_page.hpp"

using namespace Qt::StringLiterals;
using namespace kisel;

PrefixSettingsDialog::PrefixSettingsDialog(const Prefix& prefix, QWidget* parent)
    : QDialog(parent)
    , m_settings(prefix.settingsPath())
{
    setWindowTitle(tr("Prefix settings"));
    setAttribute(Qt::WA_DeleteOnClose);

    auto* layout = new QVBoxLayout(this);
    layout->setAlignment(Qt::AlignTop);

    auto* titleLabel = new QLabel(tr("<h3>Settings for the \"%1\" prefix</h3>").arg(prefix.name()));
    layout->addWidget(titleLabel);

    auto* helpLabel = new QLabel(tr("<i>Hover over the option to learn more</i>"), this);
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

    auto* runSettingsPage = new RunSettingsPage(&m_settings, this);
    runSettingsPage->layout()->setContentsMargins(0, 0, 0, 0);
    new QListWidgetItem(QIcon::fromTheme("media-playback-start"), tr("Launch"), pageListView);
    stackedPages->addWidget(runSettingsPage);

    auto* platformPage = new PlatformSettingsPage(&m_settings, this);
    platformPage->layout()->setContentsMargins(0, 0, 0, 0);
    new QListWidgetItem(QIcon::fromTheme("computer-symbolic"), tr("Platform"), pageListView);
    stackedPages->addWidget(platformPage);

    auto* compatibilityPage = new CompatibilitySettingsPage(m_settings, this);
    new QListWidgetItem(QIcon::fromTheme("tools-wizard"), tr("Compatibility"), pageListView);
    stackedPages->addWidget(compatibilityPage);

    auto* servicesPage = new ServicesSettingsPage(m_settings, this);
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
