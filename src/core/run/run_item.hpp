#pragma once

#include <QObject>

#include "core/compatibilitytools/ct.hpp"
#include "core/executablefile/executable_file.hpp"
#include "core/prefixes/prefix.hpp"
#include "core/settings/prefix_settings.hpp"

namespace kisel {
class RunItem : public QObject {
    Q_OBJECT

public:
    explicit RunItem(QObject* parent = nullptr);

    void setExecutablePath(const QString& exePath);
    [[nodiscard]] const ExecutableFile& exeFile() const;
    [[nodiscard]] QString exePath() const;
    [[nodiscard]] QString exeName() const;
    [[nodiscard]] QString exeId() const;
    [[nodiscard]] const QIcon& exeIcon() const;
    [[nodiscard]] bool exeIsValid() const;

    void setPreferredPrefix();
    void setPrefixPath(const QString& path);
    [[nodiscard]] const Prefix& prefix() const;
    [[nodiscard]] QString prefixPath() const;
    [[nodiscard]] Prefix::StorageType prefixType() const;
    [[nodiscard]] PrefixSettings* prefixSettings() const;
    [[nodiscard]] bool prefixIsValid() const;

    void setPreferredCt();
    void setCtPath(const QString& path);
    [[nodiscard]] const Ct& ct() const;
    [[nodiscard]] QString ctPath() const;

    [[nodiscard]] QString workingDirPath() const;

signals:
    void executableChanged(const kisel::ExecutableFile& exeFile);
    void prefixChanged(const kisel::Prefix& prefix);
    void ctChanged(const kisel::Ct& prefix);

public slots:
    void setPrefixByType(kisel::Prefix::StorageType type);

private:
    ExecutableFile m_exeFile;
    Prefix m_prefix;
    Ct m_ct;
    PrefixSettings* m_prefixSettings;
};
}