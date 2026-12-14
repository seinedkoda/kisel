#include "proton.hpp"

#include <QIcon>

#include "core/settings/app_settings.hpp"

using namespace kisel;

Proton::Proton(const QString& path)
    : m_dir(path)
{
}

void Proton::setPath(const QString& path)
{
    m_dir.setPath(path);
}

QString Proton::path() const
{
    return m_dir.absolutePath();
};

QDir Proton::dir() const
{
    return m_dir;
}

QString Proton::name() const
{
    return m_dir.dirName();
};

const QIcon& Proton::icon() const
{
    static const QString steamDataDirPath = APP_SETTINGS->steamDataDir().path();
    if (m_dir.absolutePath().startsWith(steamDataDirPath)) {
        static const QIcon steamIcon = QIcon::fromTheme("steam");
        return steamIcon;
    }

    static const QIcon& defaultIcon = APP_SETTINGS->defaultPixIcon();
    return defaultIcon;
}

QString Proton::runFilePath() const
{
    return m_dir.filePath(QStringLiteral("proton"));
}

bool Proton::isValid(const QString& dirPath)
{
    return QDir(dirPath).exists(QStringLiteral("proton"));
}

bool Proton::isValid() const
{
    return m_dir.exists(QStringLiteral("proton"));
}
