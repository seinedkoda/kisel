#pragma once

#include <QLabel>

#include "core/settings/base_settings.hpp"

namespace kisel {
class PlatformSettingsPage : public QWidget {
    Q_OBJECT

public:
    explicit PlatformSettingsPage(BaseSettings* settings, QWidget* parent = nullptr);

private:
    static const QStringList& storeList();

    BaseSettings* m_settings;
    bool m_isGlobalSettings;
    QLabel* m_steamFlatpakWarningLabel;
};
}