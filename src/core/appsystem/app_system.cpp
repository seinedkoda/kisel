#include "app_system.hpp"

#include <QApplicationStatic>

using namespace kisel;

// NOLINTNEXTLINE(cppcoreguidelines-avoid-non-const-global-variables)
Q_APPLICATION_STATIC(AppSystem, g_app)

AppSystem::AppSystem(QObject* parent)
    : QObject(parent)
    , m_prefixModel(new SharedPrefixModel(this))
    , m_ctModel(new CtModel(this))
    , m_ctInstallationModel(nullptr)
    , m_shortcutModel(nullptr)
{
    m_runManager = new RunManager(m_prefixModel, m_ctModel, this);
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

CtModel* AppSystem::ctModel()
{
    return m_ctModel;
}

CtInstallationModel* AppSystem::ctInstallationModel()
{
    if (m_ctInstallationModel == nullptr) {
        m_ctInstallationModel = new CtInstallationModel(this);
    }
    return m_ctInstallationModel;
}

ShortcutModel* AppSystem::shortcutModel()
{
    if (m_shortcutModel == nullptr) {
        m_shortcutModel = new ShortcutModel(this);
    }
    return m_shortcutModel;
}
