#include "ct.hpp"

#include <QIcon>

#include "core/settings/app_settings.hpp"

using namespace kisel;

Ct::Ct(const QString& path)
    : m_dir(path)
{
}

void Ct::setPath(const QString& path)
{
    m_dir.setPath(path);
}

QString Ct::path() const
{
    return m_dir.absolutePath();
};

QDir Ct::dir() const
{
    return m_dir;
}

QString Ct::name() const
{
    return m_dir.dirName();
};

const QIcon& Ct::icon() const
{
    static const QString steamDataDirPath = APP_SETTINGS->steamDataDir().path();
    if (m_dir.absolutePath().startsWith(steamDataDirPath)) {
        static const QIcon steamIcon = QIcon::fromTheme("steam");
        return steamIcon;
    }

    static const QIcon& defaultIcon = APP_SETTINGS->defaultPixIcon();
    return defaultIcon;
}

bool Ct::isValid(const QString& dirPath)
{
    return QDir(dirPath).exists(QStringLiteral("proton"));
}

bool Ct::isValid() const
{
    return m_dir.exists(QStringLiteral("proton"));
}
