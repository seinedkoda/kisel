#pragma once

#include <QLabel>
#include <QLineEdit>
#include <QRadioButton>
#include <QTabWidget>

#include "core/settings/base_settings.hpp"

namespace kisel {
class PlatformSettingsPage : public QWidget {
    Q_OBJECT

public:
    explicit PlatformSettingsPage(BaseSettings* settings, QWidget* parent = nullptr);

private slots:
    void onRadioWinePathToggled();

private:
    static const QStringList& storeList();
    static bool hasHostSpawnPermission();

    BaseSettings* m_settings;
    bool m_isGlobalSettings;
    QTabWidget* m_tabWidget;
    QLabel* m_steamFlatpakWarningLabel;
    QRadioButton* m_systemWinePathButton;
    QRadioButton* m_customWinePathButton;
    QLineEdit* m_customWinePathEdit;
    QToolButton* m_browseCustomWinePathButton;
};
}