#pragma once

#include <QSettings>

namespace kisel {

#define SETTING(Type, Name, Key, Default)                                                    \
    static constexpr QLatin1StringView Name { Key };                                         \
    void set##Name(Type value)                                                               \
    {                                                                                        \
        settings()->setValue(QLatin1StringView(Key), QVariant::fromValue(std::move(value))); \
    }                                                                                        \
    [[nodiscard]] virtual Type get##Name() const                                             \
    {                                                                                        \
        return settings()->value(QLatin1StringView(Key), Default).value<Type>();             \
    }                                                                                        \
    void reset##Name() const                                                                 \
    {                                                                                        \
        settings()->remove(QLatin1StringView(Key));                                          \
    }

class BaseSettings : public QObject {
    Q_OBJECT

public:
    explicit BaseSettings(const QString& path, QObject* parent = nullptr);

    [[nodiscard]] QString path() const;

    // Launch settings
    SETTING(QString, CustomRunCommand, "customRunCommand", QString())

    static constexpr QLatin1StringView Env { "env" };
    void insertEnvVariable(QStringView key, const QVariant& value);
    void removeEnvVariable(QStringView varName);
    [[nodiscard]] virtual QMap<QString, QVariant> envMap() const;

    // Services settings
    SETTING(bool, MangoHudEnabled, "mangohud", false);
    SETTING(bool, GamescopeEnabled, "gamescope", false);
    SETTING(QString, GamescopeArgs, "gamescopeArgs", QString())
    SETTING(bool, ObsVkCaptureEnabled, "obsvkcapture", false)
    SETTING(bool, XaliaEnabled, "xalia", false);

    // Compatibility settings
    SETTING(QString, CtPath, "ct", QString())
    SETTING(bool, NvapiEnabled, "nvapi", false)
    SETTING(bool, WaylandEnabled, "wayland", false)
    SETTING(bool, HdrEnabled, "hdr", false)
    SETTING(bool, Wow64Enabled, "wow64", true)
    SETTING(bool, SdlInputEnabled, "sdlInput", false)
    SETTING(bool, OpenGlEnabled, "opengl", false)

    // Plaform settings
    enum Platform {
        Umu = 0,
        Steam = 1,
    };
    SETTING(int, PlatformType, "platform", Umu)
    SETTING(QString, GameId, "gameId", QString())
    SETTING(QString, Store, "store", QString())
    SETTING(bool, SteamEnvEnabled, "steamEnv", true)
    SETTING(bool, SteamOverlayEnabled, "steamOverlay", true)
    SETTING(bool, OnlineFixEnabled, "onlineFix", false)
    SETTING(bool, DisableProtonSandbox, "flatpak/disableProtonSandbox", false);

protected:
    [[nodiscard]] QSettings* settings() const;

private:
    void upgradeOldData();

    QSettings* m_settings;
};
}