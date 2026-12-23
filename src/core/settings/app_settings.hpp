#pragma once

#include <QDir>
#include <QSettings>
#include <QTranslator>
#include <QVersionNumber>

#include "core/settings/base_settings.hpp"

namespace kisel {
#define APP_SETTINGS AppSettings::instance()
#define APP_DATA_DIR AppSettings::instance()->appDataDir()
#define PROTONS_DIR_LIST AppSettings::instance()->protonsDirList()

class AppSettings : public BaseSettings {
    Q_OBJECT

public:
    explicit AppSettings(QObject* parent = nullptr);
    static AppSettings* instance();

    static constexpr QLatin1StringView AppDefaultSharedPrefixName { "Default" };
    static constexpr QLatin1StringView PortablePrefixName { ".kisel-prefix" };

    // Device info
    static QString deviceArchitecture();
    static bool deviceHasV3Exstensions();
    static bool deviceSupportsVulkan();
    static QVersionNumber vulkanApiVersion();
    static bool deviceSupportsModernVulkan();

    static bool isFlatpak();

    static const QString& appConfigPath();
    static const QDir& appDataDir();
    static const QString& logFilePath();
    static const QDir& appPrefixesDir();
    static const QList<QDir>& protonsDirList();
    static const QDir& desktopShortcutsDir();
    static const QDir& startMenuShortcutsDir();
    static const QDir& appShortcutsDir();
    void createAppDirectories();

    void setLanguage(const QString& languageName);
    [[nodiscard]] QString language() const;
    void installLocale(QString localeName = "");
    void saveLocale(const QString& localeName);
    [[nodiscard]] QString locale() const;
    [[nodiscard]] QStringList languagesList() const;

    void setStyleName(const QString& styleName);
    QString styleName();
    void applyCurrentStyle();
    static const QIcon& defaultThemeIcon();
    static const QIcon& defaultPixIcon();

    // 0 - System theme
    // 1 - Kisel-Papirus-Light
    // 2 - Kisel-Papirus-Dark
    SETTING(int, IconThemeType, "iconThemeType", 0)

    enum PrefixType {
        Shared = 0,
        Individual = 1,
        Portable = 2,
        Custom = 3,
    };
    SETTING(int, DefaultPrefixType, "prefixType", PrefixType::Shared)
    SETTING(QString, PrefixesPath, "prefixesDir", appPrefixesDir().path())
    SETTING(QString, DefaultSharedPrefixName, "defaultPrefixName", AppDefaultSharedPrefixName)
    SETTING(QString, CustomPrefixPath, "customPrefixPath", QString())
    SETTING(bool, LibraryModeEnabled, "libraryMode", false)
    SETTING(int, LibraryViewMode, "libraryViewMode", 0)
    SETTING(int, LibraryIconSize, "libraryIconSize", 32)
    SETTING(bool, InstantRunEnabled, "instantRun", false)
    SETTING(bool, HideAfterRun, "hideAfterRun", true)
    SETTING(bool, UseSystemUMU, "useSystemUmu", false)
    SETTING(bool, RuntimeAutoUpdate, "runtimeAutoUpdate", true)
    SETTING(bool, LoggingEnabled, "logging", false)

    static const QDir& steamDataDir();
    [[nodiscard]] QString umuPath() const;
    static QString systemWinePath();
    static const QString& winetricksPath();
    static const QString& mangoHudPath();
    static const QString& gamescopePath();
    static const QString& obsVkCapturePath();

private:
    void upgradeOldData();
    void loadLanguageMap();

    QList<QDir> m_appDirs;
    QTranslator m_qTranslator;
    QMap<QString, QString> m_languageMap;
    QString m_currentLanguageName;
};
}
