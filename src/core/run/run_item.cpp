#include "run_item.hpp"

#include "core/appsystem/app_system.hpp"
#include "core/settings/app_settings.hpp"
#include "core/settings/prefix_settings.hpp"

using namespace Qt::StringLiterals;
using namespace kisel;

RunItem::RunItem(QObject* parent)
    : QObject(parent)
    , m_prefixSettings(new PrefixSettings(QString(), this))
{
}

void RunItem::setExecutablePath(const QString& exePath)
{
    m_exeFile.setPath(exePath);
    emit executableChanged(m_exeFile);
}

const ExecutableFile& RunItem::exeFile() const
{
    return m_exeFile;
}

QString RunItem::exePath() const
{
    return m_exeFile.path();
}

QString RunItem::exeName() const
{
    return m_exeFile.name();
}

QString RunItem::exeId() const
{
    return m_exeFile.id();
}

const QIcon& RunItem::exeIcon() const
{
    return m_exeFile.icon();
}

bool RunItem::exeIsValid() const
{
    return m_exeFile.isValid();
}

void RunItem::setPreferredPrefix()
{
    if (m_exeFile.isValid()) {
        // 1. Check the individual prefix
        const QString individualPrefixName = m_exeFile.id();
        const QString individualPrefixPath = PREFIX_MODEL->prefixPath(individualPrefixName);
        if (QFileInfo::exists(individualPrefixPath)) {
            setPrefixPath(individualPrefixPath);
            return;
        }

        // 2. Check the portable prefix
        QString portablePrefixPath = m_exeFile.dir().absoluteFilePath(AppSettings::PortablePrefixName);
        if (QFileInfo::exists(portablePrefixPath)) {
            setPrefixPath(portablePrefixPath);
            return;
        }

        // 3. If the executable file is inside the prefix, then prefer it
        const QString executablePath = m_exeFile.path();
        for (const auto& prefix : PREFIX_MODEL->list()) {
            const QString prefixPath = prefix.path();
            const QString prefixWithSlash = prefixPath.endsWith('/'_L1) ? prefixPath : prefixPath % '/'_L1;
            if (executablePath.startsWith(prefixWithSlash)) {
                setPrefixPath(prefixPath);
                return;
            }
        }
    }

    // 4. Default prefix from settings
    setPrefixByType(static_cast<AppSettings::PrefixType>(APP_SETTINGS->getDefaultPrefixType()));
}

void RunItem::setPrefixByType(kisel::AppSettings::PrefixType type)
{
    switch (type) {
    case AppSettings::PrefixType::Individual: {
        if (m_exeFile.isValid()) {
            setPrefixPath(PREFIX_MODEL->prefixPath(m_exeFile.id()));
        } else {
            setPrefixPath(QString());
        }
        break;
    }
    case AppSettings::PrefixType::Portable:
        setPrefixPath(m_exeFile.dir().absoluteFilePath(AppSettings::PortablePrefixName));
        break;
    case AppSettings::PrefixType::Custom:
        setPrefixPath(APP_SETTINGS->getCustomPrefixPath());
        break;
    default:
        setPrefixPath(PREFIX_MODEL->defaultPrefixPath());
    }
}

void RunItem::setPrefixPath(const QString& path)
{
    if (m_prefix.path() != path) {
        m_prefix.setPath(path);
        m_prefixSettings->deleteLater();
        m_prefixSettings = new PrefixSettings(m_prefix.settingsPath(), this);
        emit prefixChanged(m_prefix);
    }
}

const Prefix& RunItem::prefix() const
{
    return m_prefix;
}

QString RunItem::prefixPath() const
{
    return m_prefix.path();
}

AppSettings::PrefixType RunItem::prefixType() const
{
    const QString prefixName = m_prefix.name();

    if (m_exeFile.isValid() && prefixName == m_exeFile.id()) {
        return AppSettings::PrefixType::Individual;
    }
    if (prefixName == AppSettings::PortablePrefixName) {
        return AppSettings::PrefixType::Portable;
    }
    if (PREFIX_MODEL->containsName(prefixName)) {
        return AppSettings::PrefixType::Shared;
    }
    return AppSettings::PrefixType::Custom;
}

PrefixSettings* RunItem::prefixSettings() const
{
    return m_prefixSettings;
}

bool RunItem::prefixIsValid() const
{
    return m_prefix.isValid();
}

void RunItem::setPreferredProton()
{
    if (prefixIsValid()) {
        QString protonPath = prefixSettings()->getProtonPath();
        if (Proton::isValid(protonPath)) {
            setProtonPath(protonPath);
            return;
        }
    }

    const QString defaultProtonPath = PROTON_MODEL->defaultProtonPath();
    if (!defaultProtonPath.isEmpty()) {
        setProtonPath(defaultProtonPath);
    } else {
        qWarning() << "No default compatibility tool found";
        setProtonPath(QString());
    }
}

void RunItem::setProtonPath(const QString& path)
{
    m_proton.setPath(path);
    emit protonChanged(m_proton);
}

const Proton& RunItem::proton() const
{
    return m_proton;
}

QString RunItem::protonPath() const
{
    return m_proton.path();
}

QString RunItem::workingDirPath() const
{
    return m_exeFile.dirPath();
}

PrefixSettings::Platform RunItem::platformType() const
{
    return static_cast<PrefixSettings::Platform>(m_prefixSettings->getPlatformType());
}
