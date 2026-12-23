#include "shortcut.hpp"

#include <QProcess>
#include <QSaveFile>
#include <QStandardPaths>

#include "core/executablefile/executable_file.hpp"
#include "core/settings/app_settings.hpp"

using namespace Qt::StringLiterals;
using namespace kisel;

Shortcut::Shortcut() = default;

Shortcut::Shortcut(const QString& filePath)
{
    setPath(filePath);
    load();
}

void Shortcut::setPath(const QString& path)
{
    m_fileInfo.setFile(path);
}

bool Shortcut::load()
{
    if (!m_fileInfo.isFile()) {
        return false;
    }

    if (!parseData()) {
        m_name.clear();
        m_prefixPath.clear();
        m_exeFilePath.clear();
        m_category.clear();
        m_icon = QIcon();
        return false;
    }

    return true;
}

bool Shortcut::parseData()
{
    const QString absoluteFilePath = m_fileInfo.absoluteFilePath();
    QFile file(absoluteFilePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qWarning() << "Failed to open the shortcut for reading:" << absoluteFilePath;
        return false;
    }

    QTextStream stream(&file);

    QString line;
    bool inDesktopEntry = false;

    while (stream.readLineInto(&line)) {
        line = line.trimmed();

        if (line.isEmpty() || line.startsWith(u'#')) {
            continue;
        }

        if (line.startsWith(u'[') && line.endsWith(u']')) {
            inDesktopEntry = (line == "[Desktop Entry]"_L1);
            continue;
        }

        if (!inDesktopEntry) {
            continue;
        }

        qsizetype equalPos = line.indexOf(u'=');
        if (equalPos == -1) {
            continue;
        }

        const QString key = line.left(equalPos).trimmed();
        QString value = line.mid(equalPos + 1).trimmed();

        if (key == "Name"_L1) {
            m_name = value;
        } else if (key == "Exec"_L1 && !parseExecValue(value)) {
            return false;
        } else if (key == "Categories"_L1) {
            m_category = value.section(';', 0, 0);
        } else if (key == "Icon"_L1) {
            setIconPath(value);
        } else if (key == "StartupWMClass"_L1) {
            m_wmClass = value;
        }
    }

    return true;
}

bool Shortcut::parseExecValue(QStringView value)
{
    QStringList tokens = QProcess::splitCommand(value);
    if (tokens.isEmpty()) {
        return false;
    }

    const QDir prefixesDir(APP_SETTINGS->getPrefixesPath());

    for (int i = 0; i < tokens.size(); ++i) {
        const QString& token = tokens.at(i);
        bool isFile = token.startsWith(u'/');

        if (!isFile) {
            if (token.startsWith("-p"_L1) || token.startsWith("--prefix"_L1)) {
                qsizetype equalPos = token.indexOf(u'=');
                QString prefixValue;
                if (equalPos == -1 && i + 1 < tokens.size() && !tokens.at(i + 1).startsWith('-')) {
                    // --param value
                    prefixValue = tokens.at(i + 1);
                } else {
                    // --param=value
                    prefixValue = token.mid(equalPos + 1);
                }

                if (QFileInfo(prefixValue).isAbsolute()) {
                    m_prefixPath = prefixValue;
                } else {
                    m_prefixPath = prefixesDir.filePath(prefixValue);
                }
            }
        } else {
            m_exeFilePath = token;
        }
    }

    return true;
}

QString Shortcut::path() const
{
    return m_fileInfo.absoluteFilePath();
}

void Shortcut::setName(const QString& name)
{
    m_name = name;
}

QString Shortcut::name() const
{
    return m_name;
}

void Shortcut::setPrefixPath(const QString& path)
{
    m_prefixPath = path;
}

QString Shortcut::prefixPath() const
{
    return m_prefixPath;
}

void Shortcut::setExeFilePath(const QString& path)
{
    m_exeFilePath = path;
}

QString Shortcut::exeFilePath() const
{
    return m_exeFilePath;
}

void Shortcut::setCategory(const QString& category)
{
    m_category = category;
}

QString Shortcut::category() const
{
    return m_category;
}

void Shortcut::setIconPath(const QString& path)
{
    m_iconPath = path;
    if (QIcon::hasThemeIcon(path)) {
        m_icon = QIcon::fromTheme(path);
    } else {
        m_icon = QIcon(path);
    }
}

QString Shortcut::iconPath() const
{
    return m_iconPath;
}

const QIcon& Shortcut::icon() const
{
    return m_icon;
}

bool Shortcut::save()
{
    QSaveFile file(m_fileInfo.absoluteFilePath());
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        qCritical() << "Failed to open the file for writing:" << file.errorString();
        return false;
    }

    auto escapeExecArg = [](QString arg) {
        arg.replace('\\'_L1, R"(\\)"_L1);
        arg.replace('"'_L1, R"(\")"_L1);
        arg.replace('%'_L1, R"(%%)"_L1);
        return arg;
    };

    QByteArray escapedPrefixPath = escapeExecArg(m_prefixPath).toUtf8();
    QByteArray escapedExePath = escapeExecArg(m_exeFilePath).toUtf8();

    QString exec;
    if (APP_SETTINGS->isFlatpak()) {
        exec = "flatpak run --file-forwarding io.github.seinedkoda.kisel -p \""_L1
            % escapedPrefixPath % "\" @@ \""_L1
            % escapedExePath % "\" @@"_L1;
    } else {
        exec = "kisel -p \""_L1 % escapedPrefixPath % "\" \""_L1 % escapedExePath % "\""_L1;
    };

    QString data = QString(
        "[Desktop Entry]\n"
        "Type=Application\n"
        "Name=%1\n"
        "Exec=%2\n"
        "Icon=%3\n"
        "Categories=%4;\n"
        "StartupNotify=true\n"
        "Terminal=false\n"
        "StartupWMClass=%5\n")
                       .arg(m_name, exec, m_iconPath, m_category, m_wmClass);

    QTextStream out(&file);
    out << data;

    if (!file.setPermissions(file.permissions() | QFile::ExeUser)) {
        qWarning() << "Failed to make .desktop file executable:" << file.errorString();
    }

    if (!file.commit()) {
        qCritical() << "Failed to save changes to the file:" << file.errorString();
        return false;
    }

    return true;
}

void Shortcut::setWmClass(PrefixSettings* prefixSettings)
{
    auto platform = static_cast<PrefixSettings::Platform>(prefixSettings->getPlatformType());
    const ExecutableFile exeFile(m_exeFilePath, false);
    if (platform == PrefixSettings::Platform::Wine) {
        m_wmClass = exeFile.name().toLower();
    } else if (platform == PrefixSettings::Platform::Steam) {
        const QString steamAppId = exeFile.getSteamAppIdFromFile();
        if (steamAppId.isEmpty()) {
            m_wmClass = "steam_app_480"_L1;
        } else {
            m_wmClass = QStringLiteral("steam_app_%1").arg(steamAppId);
        }
    } else {
        const QString gameId = prefixSettings->getGameId();
        if (gameId.isEmpty()) {
            const QString steamAppId = exeFile.getSteamAppIdFromFile();
            if (steamAppId.isEmpty()) {
                m_wmClass = QStringLiteral("steam_app_%1").arg(exeFile.cleanName());
            } else {
                m_wmClass = QStringLiteral("steam_app_%1").arg(steamAppId);
            }
        } else {
            const QString prefix = "umu-"_L1;
            if (!gameId.startsWith(prefix)) {
                m_wmClass.clear(); // invalid umu-id
            }

            const QString appId = gameId.mid(prefix.size());
            m_wmClass = QStringLiteral("steam_app_%1").arg(appId);
        }
    }
}