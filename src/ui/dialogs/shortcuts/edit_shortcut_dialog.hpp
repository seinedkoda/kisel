#pragma once

#include <QDialog>

#include "core/shortcuts/shortcut.hpp"
#include "ui/widgets/edit_shortcut_widget.hpp"

namespace kisel {
class EditShortcutDialog : public QDialog {
    Q_OBJECT

public:
    explicit EditShortcutDialog(Shortcut* shortcut, QWidget* parent = nullptr);
    void accept() override;

private:
    Shortcut* m_shortcut;
    EditShortcutWidget* m_editWidget;
};
}