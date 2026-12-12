#pragma once

#include <QComboBox>
#include <QDialog>
#include <QToolButton>

#include "ui/widgets/legacy_device_info_widget.hpp"

namespace kisel {
class NewCtDialog : public QDialog {
    Q_OBJECT

public:
    explicit NewCtDialog(QWidget* parent = nullptr);

private slots:
    void fetchAvailableReleases();
    void onReleasesUpdated(bool success, const QString& errorText);
    void onInstallClicked();

private:
    QComboBox* m_ctSourceComboBox;
    QComboBox* m_releasesComboBox;
    QToolButton* m_refreshReleasesButton;
    QComboBox* m_installationLocationsComboBox;
    QPushButton* m_addToInstallationButton;
    LegacyDeviceInfoWidget* m_oldDeviceInfoWidget;
};
}