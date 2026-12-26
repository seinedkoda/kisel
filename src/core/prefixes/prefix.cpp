#include "prefix.hpp"

#include <QSaveFile>

using namespace Qt::StringLiterals;
using namespace kisel;

Prefix::Prefix(const QString& path)
{
    setPath(path);
}

void Prefix::setPath(const QString& path)
{
    m_dir.setPath(path);
}

QString Prefix::path() const
{
    return m_dir.absolutePath();
}

QDir Prefix::dir() const
{
    return m_dir;
}

QString Prefix::name() const
{
    return m_dir.dirName();
}

QString Prefix::settingsPath() const
{
    if (m_dir.path().isEmpty()) {
        return { };
    }
    return m_dir.filePath(".kisel/prefix.conf"_L1);
}

bool Prefix::isValid() const
{
    return !m_dir.path().isEmpty() && m_dir.exists("pfx.lock"_L1);
}

bool Prefix::makeMinimalFiles() const
{
    if (m_dir.path().isEmpty() || !m_dir.mkpath(".") || !m_dir.mkpath(".kisel"_L1)) {
        return false;
    }

    QSaveFile file(m_dir.filePath("pfx.lock"_L1));
    if (file.open(QIODevice::WriteOnly)) {
        return file.commit();
    }

    return false;
}

QDir Prefix::iconsDir() const
{
    if (m_dir.path().isEmpty()) {
        return { };
    }
    return { m_dir.absoluteFilePath(".kisel/icons"_L1) };
}
