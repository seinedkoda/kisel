#pragma once

#include <QDir>

namespace kisel {
class Ct {
public:
    explicit Ct(const QString& path = "");

    void setPath(const QString& path);
    [[nodiscard]] QString path() const;
    [[nodiscard]] QDir dir() const;
    [[nodiscard]] QString name() const;
    [[nodiscard]] const QIcon& icon() const;
    static bool isValid(const QString& dirPath);
    [[nodiscard]] bool isValid() const;

private:
    QDir m_dir;
};
}
