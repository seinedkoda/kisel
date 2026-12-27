#pragma once

#include <QFileInfo>
#include <QIcon>

#include "core/settings/prefix_settings.hpp"

namespace kisel {
class Shortcut {
public:
    explicit Shortcut();
    explicit Shortcut(const QString& filePath);

    void setPath(const QString& path);
    bool load();
    [[nodiscard]] QString path() const;
    void setName(const QString& name);
    [[nodiscard]] QString name() const;
    void setPrefixPath(const QString& path);
    [[nodiscard]] QString prefixPath() const;
    void setExeFilePath(const QString& path);
    [[nodiscard]] QString exeFilePath() const;
    void setCategory(const QString& category);
    [[nodiscard]] QString category() const;
    void setIconPath(const QString& path);
    [[nodiscard]] QString iconPath() const;
    [[nodiscard]] const QIcon& icon() const;
    bool save();
    void setWmClass(PrefixSettings* prefixSettings);

private:
    bool parseExecValue(QStringView value);
    bool parseData();
    static QString escapeDesktopString(QString value);
    static QString unescapeDesktopString(const QString& value);

    QFileInfo m_fileInfo;
    QString m_name;
    QString m_prefixPath;
    QString m_exeFilePath;
    QString m_category;
    QString m_iconPath;
    QString m_wmClass;
    QIcon m_icon;
};
}
