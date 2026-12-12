#include "compatibility_settings_page.hpp"

#include <QCheckBox>
#include <QComboBox>
#include <QLabel>
#include <QToolButton>
#include <QVBoxLayout>

#include "core/appsystem/app_system.hpp"
#include "core/compatibilitytools/ct_model.hpp"
#include "ui/lists/ct_list_widget.hpp"
#include "ui/primitives/line.hpp"

using namespace Qt::StringLiterals;
using namespace kisel;

CompatibilitySettingsPage::CompatibilitySettingsPage(BaseSettings& settings, QWidget* parent)
    : QWidget(parent)
    , m_settings(settings)
    , m_oldDeviceInfoWidget(new LegacyDeviceInfoWidget(this))
{
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);

    auto* tabWidget = new QTabWidget(this);
    layout->addWidget(tabWidget);

    auto* generalSettingsWidget = new QWidget(this);
    tabWidget->addTab(generalSettingsWidget, tr("General"));

    auto* generalSettingsLayout = new QVBoxLayout(generalSettingsWidget);
    generalSettingsLayout->setAlignment(Qt::AlignTop);

    auto* ctLabel = new QLabel(tr("Compatibility tool"), this);
    generalSettingsLayout->addWidget(ctLabel);

    auto* ctWidget = new QWidget(this);
    generalSettingsLayout->addWidget(ctWidget);

    auto* ctLayout = new QHBoxLayout(ctWidget);
    ctLayout->setContentsMargins(0, 0, 0, 0);

    auto* ctComboBox = new QComboBox(this);
    ctComboBox->setPlaceholderText(tr("<No installed>"));
    ctComboBox->setModel(CT_MODEL);
    int prefixCtIndex = CT_MODEL->indexOfPath(m_settings.getCtPath());
    if (prefixCtIndex != -1) {
        ctComboBox->setCurrentIndex(prefixCtIndex);
    } else {
        ctComboBox->setCurrentIndex(CT_MODEL->indexOfPath(CT_MODEL->defaultCtPath()));
    }
    ctLayout->addWidget(ctComboBox);
    connect(ctComboBox, &QComboBox::currentIndexChanged, this, [this, ctComboBox](int index) {
        m_settings.setCtPath(CT_MODEL->pathAtRow(index));
        m_oldDeviceInfoWidget->setHidden(LegacyDeviceInfoWidget::isCompatibleCt(ctComboBox->currentText()));
    });

    generalSettingsLayout->addWidget(m_oldDeviceInfoWidget);
    m_oldDeviceInfoWidget->setHidden(LegacyDeviceInfoWidget::isCompatibleCt(ctComboBox->currentText()));

    generalSettingsLayout->addWidget(new Line(this));

    auto* nvapiCheckBox = new QCheckBox("NVAPI"_L1, this);
    nvapiCheckBox->setToolTip(tr("Enable NVIDIA's NVAPI GPU support library"));
    nvapiCheckBox->setChecked(m_settings.getNvapiEnabled());
    connect(nvapiCheckBox, &QCheckBox::clicked, this, [this](bool checked) {
        m_settings.setNvapiEnabled(checked);
    });
    generalSettingsLayout->addWidget(nvapiCheckBox);

    auto* waylandCheckBox = new QCheckBox(tr("Enable Wayland driver"), this);
    waylandCheckBox->setChecked(m_settings.getWaylandEnabled());
    connect(waylandCheckBox, &QCheckBox::clicked, this, [this](bool checked) {
        m_settings.setWaylandEnabled(checked);
    });
    generalSettingsLayout->addWidget(waylandCheckBox);

    auto* hdrCheckBox = new QCheckBox("HDR"_L1, this);
    hdrCheckBox->setToolTip(tr("Enabling HDR auto-enables the wine-wayland driver as it is a requirement"));
    hdrCheckBox->setChecked(m_settings.getHdrEnabled());
    connect(hdrCheckBox, &QCheckBox::clicked, this, [this](bool checked) {
        m_settings.setHdrEnabled(checked);
    });
    generalSettingsLayout->addWidget(hdrCheckBox);

    auto* wow64CheckBox = new QCheckBox(tr("Enable WOW64"));
    wow64CheckBox->setToolTip(tr("Compatibility with 32-bit applications"));
    wow64CheckBox->setChecked(m_settings.getWow64Enabled());
    connect(wow64CheckBox, &QCheckBox::clicked, this, [this](bool checked) {
        m_settings.setWow64Enabled(checked);
    });
    generalSettingsLayout->addWidget(wow64CheckBox);

    auto* sdlInputCheckBox = new QCheckBox(tr("SDL input instead of HIDRAW/Steam Input"));
    sdlInputCheckBox->setChecked(m_settings.getSdlInputEnabled());
    connect(sdlInputCheckBox, &QCheckBox::clicked, this, [this](bool checked) {
        m_settings.setSdlInputEnabled(checked);
    });
    generalSettingsLayout->addWidget(sdlInputCheckBox);

    auto* openglCheckBox = new QCheckBox(tr("OpenGL instead of Vulkan"));
    openglCheckBox->setChecked(m_settings.getOpenGlEnabled());
    connect(openglCheckBox, &QCheckBox::clicked, this, [this](bool checked) {
        m_settings.setOpenGlEnabled(checked);
    });
    generalSettingsLayout->addWidget(openglCheckBox);

    auto* ctListWidget = new CtListWidget(this);
    tabWidget->addTab(ctListWidget, tr("Compatibility Tools"));
}
