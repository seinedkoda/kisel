#pragma once

#include <QCheckBox>
#include <QDialog>

#include "core/shortcuts/shortcut.hpp"
#include "ui/widgets/edit_shortcut_widget.hpp"

namespace kisel {
class CreateShortcutsDialog : public QDialog {
    Q_OBJECT

public:
    explicit CreateShortcutsDialog(const QString& exeFilePath, const QModelIndex& parentIndex, QWidget* parent = nullptr);
    explicit CreateShortcutsDialog(const RunItem& runItem, QWidget* parent = nullptr);

    void accept() override;

    [[nodiscard]] const Shortcut& shortcut() const;

private:
    void setupUi();

    Shortcut m_shortcut;
    QModelIndex m_parentIndex;
    EditShortcutWidget* m_editWidget;
    QCheckBox* m_startMenuCheckBox;
    QCheckBox* m_desktopCheckBox;
    QCheckBox* m_libraryCheckBox;
};
}