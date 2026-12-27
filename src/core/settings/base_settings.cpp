#include "base_settings.hpp"

using namespace Qt::StringLiterals;
using namespace kisel;

BaseSettings::BaseSettings(const QString& path, QObject* parent)
    : QObject(parent)
    , m_settings(new QSettings(path, QSettings::IniFormat, this))
{
    upgradeOldData();
}

QSettings* BaseSettings::settings() const
{
    return m_settings;
}

QString BaseSettings::path() const
{
    return m_settings->fileName();
}

void BaseSettings::upgradeOldData()
{
    // 1.5 -> 1.6
    if (m_settings->contains("steam"_L1)) {
        qInfo() << "[UPGRADE 1.5 -> 1.6]: Updating the \"steam\" value";
        bool steam = m_settings->value("steam"_L1).toBool();
        Platform platform = steam ? Platform::Steam : Platform::Umu;
        setPlatformType(platform);
        m_settings->remove("steam"_L1);
    }
}

void BaseSettings::insertEnvVariable(QStringView key, const QVariant& value)
{
    m_settings->beginGroup(Env);
    m_settings->setValue(key, value);
    m_settings->endGroup();
}

void BaseSettings::removeEnvVariable(QStringView varName)
{
    m_settings->beginGroup(Env);
    m_settings->remove(varName);
    m_settings->endGroup();
}

QMap<QString, QVariant> BaseSettings::envMap() const
{
    QMap<QString, QVariant> map;

    m_settings->beginGroup(Env);
    const QStringList keys = m_settings->childKeys();
    for (const auto& key : keys) {
        map.insert(key, m_settings->value(key));
    }
    m_settings->endGroup();

    return map;
}
