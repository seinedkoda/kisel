#pragma once

#include <QObject>

#include "core/compatibilitytools/ct_installation_model.hpp"
#include "core/compatibilitytools/ct_model.hpp"
#include "core/prefixes/prefix_model.hpp"
#include "core/run/run_manager.hpp"
#include "core/shortcuts/shortcut_model.hpp"

namespace kisel {
#define APP_SYSTEM AppSystem::instance()
#define RUN_MANAGER AppSystem::instance()->runManager()
#define PREFIX_MODEL AppSystem::instance()->prefixModel()
#define CT_MODEL AppSystem::instance()->ctModel()
#define CT_INSTALLATION_MODEL AppSystem::instance()->ctInstallationModel()
#define SHORTCUT_MODEL AppSystem::instance()->shortcutModel()

class AppSystem : public QObject {
public:
    explicit AppSystem(QObject* parent = nullptr);
    static AppSystem* instance();

    RunManager* runManager();
    SharedPrefixModel* prefixModel();
    CtModel* ctModel();
    CtInstallationModel* ctInstallationModel();
    ShortcutModel* shortcutModel();

private:
    RunManager* m_runManager;
    SharedPrefixModel* m_prefixModel;
    CtModel* m_ctModel;
    CtInstallationModel* m_ctInstallationModel;
    ShortcutModel* m_shortcutModel;
};
}