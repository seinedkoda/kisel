#pragma once

#include <QObject>

#include "core/compatibilitytools/proton_installation_model.hpp"
#include "core/compatibilitytools/proton_model.hpp"
#include "core/prefixes/prefix_model.hpp"
#include "core/run/run_manager.hpp"
#include "core/shortcuts/shortcut_model.hpp"

namespace kisel {
#define APP_SYSTEM AppSystem::instance()
#define RUN_MANAGER AppSystem::instance()->runManager()
#define PREFIX_MODEL AppSystem::instance()->prefixModel()
#define PROTON_MODEL AppSystem::instance()->protonModel()
#define PROTON_INSTALLATION_MODEL AppSystem::instance()->protonInstallationModel()
#define SHORTCUT_MODEL AppSystem::instance()->shortcutModel()

class AppSystem : public QObject {
public:
    explicit AppSystem(QObject* parent = nullptr);
    static AppSystem* instance();

    RunManager* runManager();
    SharedPrefixModel* prefixModel();
    ProtonModel* protonModel();
    ProtonInstallationModel* protonInstallationModel();
    ShortcutModel* shortcutModel();

private:
    RunManager* m_runManager;
    SharedPrefixModel* m_prefixModel;
    ProtonModel* m_protonModel;
    ProtonInstallationModel* m_protonInstallationModel;
    ShortcutModel* m_shortcutModel;
};
}