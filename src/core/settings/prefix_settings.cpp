#include "prefix_settings.hpp"

using namespace Qt::StringLiterals;
using namespace kisel;

PrefixSettings::PrefixSettings(const QString& path, QObject* parent)
    : BaseSettings(path, parent)
    , m_appSettings(APP_SETTINGS)
{
}

QMap<QString, QVariant> PrefixSettings::envMap() const
{
    QMap<QString, QVariant> map;

    settings()->beginGroup(Env);
    const QStringList keys = settings()->childKeys();

    if (keys.isEmpty()) {
        settings()->endGroup();
        return m_appSettings->envMap();
    }

    for (const auto& key : keys) {
        map.insert(key, settings()->value(key));
    }
    settings()->endGroup();

    return map;
}
