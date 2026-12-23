#pragma once

#include <QDialog>

namespace kisel {
class PrefixListDialog : public QDialog {
    Q_OBJECT

public:
    explicit PrefixListDialog(QWidget* parent = nullptr);
};
}