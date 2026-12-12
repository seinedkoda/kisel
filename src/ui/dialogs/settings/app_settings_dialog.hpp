#pragma once

#include <QDialog>

namespace kisel {
class AppSettingsDialog : public QDialog {
    Q_OBJECT

public:
    explicit AppSettingsDialog(QWidget* parent = nullptr);
};
}