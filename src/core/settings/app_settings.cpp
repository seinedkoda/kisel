#include "app_settings.hpp"

#include <QApplication>
#include <QApplicationStatic>
#include <QFileInfo>
#include <QProcessEnvironment>
#include <QStandardPaths>
#include <QStyle>
#include <QStyleFactory>
#include <QStyleHints>
#include <QVulkanInstance>

using namespace Qt::StringLiterals;
using namespace kisel;

// NOLINTNEXTLINE(cppcoreguidelines-avoid-non-const-global-variables)
Q_APPLICATION_STATIC(AppSettings, g_appSettings)

AppSettings::AppSettings(QObject* parent)
    : BaseSettings(appConfigPath(), parent)
{
    upgradeOldData();

    m_appDirs = { appPrefixesDir(), protonsDirList().first(), appShortcutsDir() };

    QIcon::setThemeSearchPaths(QIcon::themeSearchPaths() << ":/thirdparty");

    if (QGuiApplication::styleHints()->colorScheme() == Qt::ColorScheme::Dark) {
        QIcon::setFallbackThemeName("Kisel-Papirus-Dark");
    } else {
        QIcon::setFallbackThemeName("Kisel-Papirus-Light");
    }

    int iconTheme = getIconThemeType();
    if (iconTheme == 1) {
        QIcon::setThemeName("Kisel-Papirus-Light");
    } else if (iconTheme == 2) {
        QIcon::setThemeName("Kisel-Papirus-Dark");
    }

    loadLanguageMap();
}

AppSettings* AppSettings::instance()
{
    return g_appSettings;
}

void AppSettings::createAppDirectories()
{
    for (const auto& dir : std::as_const(m_appDirs)) {
        if (!dir.exists() && !dir.mkpath(".")) {
            qCritical() << "Failed to create important directory:" << dir.absolutePath();
        }
    }
}

void AppSettings::upgradeOldData()
{
    // 1.5 -> 1.6
    if (isFlatpak() && !QFileInfo::exists(appConfigPath())) {
        const QString homeAppConfigPath = QDir::home().absoluteFilePath(".config/kisel/kisel.conf"_L1);
        if (!QFileInfo::exists(homeAppConfigPath)) {
            return;
        }

        qInfo() << "[UPGRADE 1.5 -> 1.6]: Copying the home configuration file into the Flatpak sandbox";
        qInfo() << homeAppConfigPath << " > " << appConfigPath();

        if (!QFile::copy(homeAppConfigPath, appConfigPath())) {
            qWarning() << "Failed to copy the configuration file";
        }

        if (settings()->value(PrefixesPath).isNull()) {
            qInfo() << "[UPGRADE 1.5 -> 1.6]: Setting the old prefixes directory as the default";
            setPrefixesPath(QDir::home().filePath(".local/share/kisel/prefixes"_L1));
        }
    }

    // 1.4 -> 1.5
    if (settings()->contains("defaultPrefix"_L1)) {
        qInfo() << "[UPGRADE 1.4 -> 1.5]: Updating the \"defaultPrefix\" value";
        QString defaultPrefix = settings()->value("defaultPrefix"_L1).toString();
        setDefaultSharedPrefixName(QFileInfo(defaultPrefix).fileName());
        settings()->remove("defaultPrefix"_L1);
    }

    if (settings()->contains("individualPrefix"_L1)) {
        qInfo() << "[UPGRADE 1.4 -> 1.5]: Updating the \"individualPrefix\" value";
        bool individualPrefix = settings()->value("individualPrefix"_L1).toBool();
        setDefaultPrefixType(individualPrefix ? AppSettings::PrefixType::Individual : AppSettings::PrefixType::Shared);
        settings()->remove("individualPrefix"_L1);
    }
}

QString AppSettings::deviceArchitecture()
{
    static QString arch = QSysInfo::currentCpuArchitecture().toLower();

    if (arch == "x86_64"_L1 || arch == "amd64"_L1) {
        return "x86_64"_L1;
    }

    if (arch == "arm64"_L1 || arch == "aarch64"_L1) {
        return "aarch64"_L1;
    }

    return "unknown"_L1;
}

bool AppSettings::deviceHasV3Exstensions()
{
    static const bool hasV3Extensions = [] {
        if (deviceArchitecture() != "x86_64"_L1) {
            return false;
        }
#if (defined(__x86_64__) || defined(_M_X64)) && (defined(__GNUC__) || defined(__clang__))
        return __builtin_cpu_supports("avx2") && __builtin_cpu_supports("fma") && __builtin_cpu_supports("bmi2");
#else
        return false;
#endif
    }();
    return hasV3Extensions;
}

bool AppSettings::deviceSupportsVulkan()
{
    QVulkanInstance vulkanInstance;
    static bool supportsVulkan = vulkanInstance.create();
    return supportsVulkan;
}

QVersionNumber AppSettings::vulkanApiVersion()
{
    static const QVersionNumber vulkanApiVersion = [] {
        QVulkanInstance vulkanInstance;
        if (!vulkanInstance.create()) {
            return QVersionNumber();
        }
        return vulkanInstance.supportedApiVersion();
    }();
    return vulkanApiVersion;
}

bool AppSettings::deviceSupportsModernVulkan()
{
    static QVersionNumber modernApiVersion(1, 4);
    return vulkanApiVersion() >= modernApiVersion;
}

bool AppSettings::isFlatpak()
{
    static bool isFlatpak = QProcessEnvironment::systemEnvironment().contains("FLATPAK_ID"_L1);
    return isFlatpak;
}

void AppSettings::loadLanguageMap()
{
    const QStringList translationFiles = QDir(":/i18n"_L1).entryList({ "kisel_*.qm"_L1 });
    for (const QString& fileName : translationFiles) {
        const QString code = fileName.mid(6, fileName.lastIndexOf('.') - 6);
        const QString name = QLocale(code).nativeLanguageName();
        m_languageMap.insert(name, code);
    }
}

const QString& AppSettings::appConfigPath()
{
    static QString appConfigFilePath = QDir(QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation)).filePath("kisel.conf"_L1);
    return appConfigFilePath;
}

const QDir& AppSettings::appDataDir()
{
    static QDir dir(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation));
    return dir;
}

const QString& AppSettings::logFilePath()
{
    static QString logFilePath = appDataDir().filePath("kisel.log"_L1);
    return logFilePath;
}

const QDir& AppSettings::appPrefixesDir()
{
    static QDir dir(appDataDir().filePath("prefixes/"_L1));
    return dir;
}

const QList<QDir>& AppSettings::protonsDirList()
{
    static const QList<QDir> list = [] {
        QList<QDir> l {
            appDataDir().filePath("compatibilitytools.d/"_L1),
            steamDataDir().filePath("compatibilitytools.d/"_L1),
        };
        if (isFlatpak()) {
            l.append(QDir::home().filePath(".local/share/kisel/compatibilitytools.d/"_L1));
        }
        return l;
    }();

    return list;
}

const QDir& AppSettings::startMenuShortcutsDir()
{
    if (isFlatpak()) {
        static QDir flatpakDir(QDir::home().filePath(".local/share/applications"_L1)); // or "--filesystem=xdg-data/applications"
        return flatpakDir;
    }
    static QDir dir(QStandardPaths::writableLocation(QStandardPaths::ApplicationsLocation));
    return dir;
}

const QDir& AppSettings::desktopShortcutsDir()
{
    static QDir dir(QStandardPaths::writableLocation(QStandardPaths::DesktopLocation));
    return dir;
}

const QDir& AppSettings::appShortcutsDir()
{
    static QDir dir(appDataDir().filePath("shortcuts"_L1));
    return dir;
}

void AppSettings::setLanguage(const QString& languageName)
{
    if (!m_languageMap.contains(languageName)) {
        return;
    }

    const QString localeName = m_languageMap.value(languageName);
    installLocale(localeName);
    saveLocale(localeName);
}

QString AppSettings::language() const
{
    return m_currentLanguageName;
}

void AppSettings::installLocale(QString localeName)
{
    if (localeName.isEmpty()) {
        localeName = locale();
    }

    QLocale locale(localeName);
    if (m_qTranslator.load(locale, "kisel"_L1, "_"_L1, ":/i18n"_L1)) {
        if (qApp != nullptr) {
            qApp->removeTranslator(&m_qTranslator);
            if (qApp->installTranslator(&m_qTranslator)) {
                m_currentLanguageName = locale.nativeLanguageName();
            }
        }
    }
}

void AppSettings::saveLocale(const QString& localeName)
{
    settings()->setValue("locale"_L1, localeName);
}

QString AppSettings::locale() const
{
    return settings()->value("locale"_L1, QLocale::system().name()).toString();
}

QStringList AppSettings::languagesList() const
{
    return m_languageMap.keys();
}

void AppSettings::setStyleName(const QString& styleName)
{
    if (QStyle* style = QStyleFactory::create(styleName)) {
        QApplication::setStyle(style);
        settings()->setValue("style"_L1, styleName);
    }
}

QString AppSettings::styleName()
{
    return settings()->value("style"_L1, QApplication::style()->objectName()).toString();
}

void AppSettings::applyCurrentStyle()
{
    if (QStyle* style = QStyleFactory::create(styleName())) {
        QApplication::setStyle(style);
    }
}

const QIcon& AppSettings::defaultThemeIcon()
{
    static const QIcon icon = QIcon::fromTheme(APP_DESKTOP_NAME);
    return icon;
}

const QIcon& AppSettings::defaultPixIcon()
{
    static const QIcon icon(":/icons/kisel-256x256.png"_L1);
    return icon;
}

const QDir& AppSettings::steamDataDir()
{
    static QDir steamDir(QDir::home().filePath(".local/share/Steam"_L1));
    return steamDir;
}

QString AppSettings::umuPath() const
{
    if (isFlatpak()) {
        return "/app/lib/kisel/umu-run"_L1;
    }

    if (!getUseSystemUMU() && QFileInfo::exists("/usr/lib/kisel/umu-run"_L1)) {
        return "/usr/lib/kisel/umu-run"_L1;
    }

    static QString systemUmuPath = QStandardPaths::findExecutable("umu-run"_L1);
    return systemUmuPath;
}

QString AppSettings::systemWinePath()
{
    static QString systemWinePath = QStandardPaths::findExecutable("wine"_L1);
    return systemWinePath;
}

const QString& AppSettings::winetricksPath()
{
    static QString winetricksPath = QStandardPaths::findExecutable("winetricks"_L1);
    return winetricksPath;
}

const QString& AppSettings::mangoHudPath()
{
    static QString mangoHudPath = QStandardPaths::findExecutable("mangohud"_L1);
    return mangoHudPath;
}

const QString& AppSettings::gamescopePath()
{
    static QString gamescopePath = QStandardPaths::findExecutable("gamescope"_L1);
    return gamescopePath;
}

const QString& AppSettings::obsVkCapturePath()
{
    static QString obsVkCapturePath = QStandardPaths::findExecutable("obs-gamecapture"_L1);
    return obsVkCapturePath;
}
