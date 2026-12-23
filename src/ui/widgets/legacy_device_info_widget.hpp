#pragma once

#include <QWidget>

namespace kisel {
class LegacyDeviceInfoWidget : public QWidget {
    Q_OBJECT
public:
    explicit LegacyDeviceInfoWidget(QWidget* parent = nullptr);

    static bool isCompatibleProton(const QString& protonName);
};
}