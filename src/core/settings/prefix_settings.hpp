#pragma once

#include "app_settings.hpp"

namespace kisel {
#define PREFIX_SETTING_OR_GLOBAL(Type, Name)                                  \
    Type get##Name() const override                                           \
    {                                                                         \
        return settings()->value(BaseSettings::Name,                          \
                             QVariant::fromValue(m_appSettings->get##Name())) \
            .value<Type>();                                                   \
    }

class PrefixSettings : public BaseSettings {
    Q_OBJECT

public:
    explicit PrefixSettings(const QString& path, QObject* parent = nullptr);

    // Launch
    PREFIX_SETTING_OR_GLOBAL(QString, CustomRunCommand)
    [[nodiscard]] QMap<QString, QVariant> envMap() const override;

    // Services
    PREFIX_SETTING_OR_GLOBAL(bool, MangoHudEnabled)
    PREFIX_SETTING_OR_GLOBAL(bool, GamescopeEnabled)
    PREFIX_SETTING_OR_GLOBAL(QString, GamescopeArgs)
    PREFIX_SETTING_OR_GLOBAL(bool, ObsVkCaptureEnabled)
    PREFIX_SETTING_OR_GLOBAL(bool, XaliaEnabled)

    // Compatibility
    PREFIX_SETTING_OR_GLOBAL(QString, ProtonPath)
    PREFIX_SETTING_OR_GLOBAL(bool, NvapiEnabled)
    PREFIX_SETTING_OR_GLOBAL(bool, WaylandEnabled)
    PREFIX_SETTING_OR_GLOBAL(bool, HdrEnabled)
    PREFIX_SETTING_OR_GLOBAL(bool, Wow64Enabled)
    PREFIX_SETTING_OR_GLOBAL(bool, SdlInputEnabled)
    PREFIX_SETTING_OR_GLOBAL(bool, OpenGlEnabled)

    // Platform
    PREFIX_SETTING_OR_GLOBAL(int, PlatformType)
    PREFIX_SETTING_OR_GLOBAL(bool, SteamEnvEnabled)
    PREFIX_SETTING_OR_GLOBAL(bool, SteamOverlayEnabled)
    PREFIX_SETTING_OR_GLOBAL(bool, OnlineFixEnabled)
    PREFIX_SETTING_OR_GLOBAL(bool, DisableProtonSandbox)
    PREFIX_SETTING_OR_GLOBAL(bool, UseSystemWine)
    PREFIX_SETTING_OR_GLOBAL(QString, WinePath)

private:
    AppSettings* m_appSettings;
};
}