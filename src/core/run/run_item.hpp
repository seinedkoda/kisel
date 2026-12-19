#pragma once

#include <QObject>

#include "core/compatibilitytools/proton.hpp"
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
    [[nodiscard]] AppSettings::PrefixType prefixType() const;
    [[nodiscard]] PrefixSettings* prefixSettings() const;
    [[nodiscard]] bool prefixIsValid() const;
    void setPreferredProton();
    void setProtonPath(const QString& path);
    [[nodiscard]] const Proton& proton() const;
    [[nodiscard]] QString protonPath() const;
    [[nodiscard]] QString workingDirPath() const;
    [[nodiscard]] PrefixSettings::Platform platformType() const;

signals:
    void executableChanged(const kisel::ExecutableFile& exeFile);
    void prefixChanged(const kisel::Prefix& prefix);
    void protonChanged(const kisel::Proton& prefix);

public slots:
    void setPrefixByType(kisel::AppSettings::PrefixType type);

private:
    ExecutableFile m_exeFile;
    Prefix m_prefix;
    Proton m_proton;
    PrefixSettings* m_prefixSettings;
};
}