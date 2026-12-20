#pragma once

#include <QFileInfo>
#include <QIcon>

namespace kisel {
class ExecutableFile {
public:
    explicit ExecutableFile(const QString& path = "", bool loadIcon = true);

    void setPath(const QString& newPath, bool updateIcon = true);
    [[nodiscard]] QString cleanName() const;
    [[nodiscard]] QString id() const;
    [[nodiscard]] QString path() const;
    [[nodiscard]] QDir dir() const;
    [[nodiscard]] QString dirPath() const;
    [[nodiscard]] QString name() const;
    [[nodiscard]] QString baseName() const;
    [[nodiscard]] bool isValid() const;
    [[nodiscard]] bool isMsi() const;
    [[nodiscard]] bool isCmd() const;
    [[nodiscard]] const QIcon& icon() const;
    [[nodiscard]] QString saveIcon(const QDir& outputDir, QSize size = QSize(256, 256)) const;
    static QFileInfo getExecutableFileInfo(QWidget* parent, const QString& dirPath);
    [[nodiscard]] QString getSteamAppIdFromFile() const;

private:
    void updateId();
    void loadIcon();
    [[nodiscard]] QString findBestIconGroupName() const;
    [[nodiscard]] bool extractIconGroup(const QString& groupName, const QString& outputPath) const;

    QString m_id;
    QFileInfo m_fileInfo;
    QIcon m_icon;
};
}