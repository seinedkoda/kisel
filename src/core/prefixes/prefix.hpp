#pragma once

#include <QDir>

namespace kisel {
class Prefix {
public:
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