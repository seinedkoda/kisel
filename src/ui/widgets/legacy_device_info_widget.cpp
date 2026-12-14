#include "legacy_device_info_widget.hpp"

#include <QHBoxLayout>
#include <QLabel>

#include "core/settings/app_settings.hpp"

using namespace kisel;

LegacyDeviceInfoWidget::LegacyDeviceInfoWidget(QWidget* parent)
    : QWidget(parent)
{
    auto* layout = new QHBoxLayout(this);
    layout->setAlignment(Qt::AlignLeft);

    auto* infoIcon = new QLabel(this);
    infoIcon->setPixmap(QIcon::fromTheme("help-about").pixmap(16, 16));
    layout->addWidget(infoIcon);

    auto* infoLabel = new QLabel(tr("Your device does not support Vulkan 1.4 or higher. It is recommended to select Proton-CachyOS for compatibility."), this);
    infoLabel->setWordWrap(true);
    infoLabel->setSizePolicy(QSizePolicy::MinimumExpanding, QSizePolicy::Minimum);
    layout->addWidget(infoLabel);
}

bool LegacyDeviceInfoWidget::isCompatibleProton(const QString& protonName)
{
    if (APP_SETTINGS->deviceSupportsModernVulkan()) {
        return true;
    }
    return protonName.contains(QStringLiteral("cachyos"), Qt::CaseInsensitive);
}