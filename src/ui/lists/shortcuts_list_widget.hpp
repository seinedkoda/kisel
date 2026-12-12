#pragma once

#include <QTreeView>
#include <QSortFilterProxyModel>

namespace kisel {
class ShortcutsListWidget : public QWidget {
    Q_OBJECT

public:
    explicit ShortcutsListWidget(QWidget* parent = nullptr);

private slots:
    void onContextMenuRequest(const QPoint& pos);

private:
    QString selectExecutableFile();
    void createShortcutFromExePath(const QString& exeFilePath, const QModelIndex& parentIndex = { });

    QSortFilterProxyModel* m_proxyModel;
    QTreeView* m_treeView;
};
}