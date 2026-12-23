#pragma once

#include <QDialog>
#include <QTableWidget>

namespace kisel {
class AboutAppDialog : public QDialog {
    Q_OBJECT

public:
    explicit AboutAppDialog(QWidget* parent = nullptr);

private:
    static void addRowItem(QTableWidget* table, const QString& name, const QString& value);
    static void fitTableHeight(QTableWidget* table);
    void addCopyAction(QTableWidget* table);
    static void copySelection(QTableWidget* table);
};
}