#pragma once

#include <QDialog>
#include <QLineEdit>

#include "core/prefixes/prefix.hpp"

namespace kisel {
class CreatePrefixDialog : public QDialog {
    Q_OBJECT

public:
    explicit CreatePrefixDialog(QWidget* parent = nullptr);

    Prefix* createdPrefix();

private:
    Prefix* m_createdPrefix;
    QLineEdit* m_nameInput;
    QPushButton* m_saveButton;
};
}