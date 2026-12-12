#pragma once

#include <QDir>

namespace kisel {
class Prefix {
public:
    enum StorageType {
        Shared = 0,
        Individual = 1,
        Portable = 2,
    };

    explicit Prefix(const QString& path = "");

    void setPath(const QString& path);
    [[nodiscard]] QString path() const;
    [[nodiscard]] QDir dir() const;
    [[nodiscard]] QString name() const;
    [[nodiscard]] QString settingsPath() const;
    [[nodiscard]] bool isValid() const;
    bool makeMinimalFiles() const;
    [[nodiscard]] QDir iconsDir() const;

private:
    QDir m_dir;
};
}