#include "app_system.hpp"

#include <QApplicationStatic>

using namespace kisel;

// NOLINTNEXTLINE(cppcoreguidelines-avoid-non-const-global-variables)
Q_APPLICATION_STATIC(AppSystem, g_app)

AppSystem::AppSystem(QObject* parent)
    : QObject(parent)
    , m_prefixModel(new SharedPrefixModel(this))
    , m_protonModel(new ProtonModel(this))
    , m_protonInstallationModel(nullptr)
    , m_shortcutModel(nullptr)
{
    m_runManager = new RunManager(m_prefixModel, m_protonModel, this);
}

AppSystem* AppSystem::instance()
{
    return g_app();
}

RunManager* AppSystem::runManager()
{
    return m_runManager;
}

SharedPrefixModel* AppSystem::prefixModel()
{
    return m_prefixModel;
}

ProtonModel* AppSystem::protonModel()
{
    return m_protonModel;
}

ProtonInstallationModel* AppSystem::protonInstallationModel()
{
    if (m_protonInstallationModel == nullptr) {
        m_protonInstallationModel = new ProtonInstallationModel(this);
    }
    return m_protonInstallationModel;
}

ShortcutModel* AppSystem::shortcutModel()
{
    if (m_shortcutModel == nullptr) {
        m_shortcutModel = new ShortcutModel(this);
    }
    return m_shortcutModel;
}
