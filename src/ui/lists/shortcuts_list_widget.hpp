#pragma once

#include <QSortFilterProxyModel>
#include <QTreeView>

#include "core/shortcuts/shortcut_node.hpp"

namespace kisel {
class ShortcutsListWidget : public QWidget {
    Q_OBJECT

public:
    explicit ShortcutsListWidget(QWidget* parent = nullptr);

    static QMenu* createContextMenu(QWidget* parent, const QModelIndexList& indexes, const QModelIndex& currentIndex);

private slots:
    void onContextMenuRequest(const QPoint& pos);

private:
    static void addEditAction(QMenu* menu, const QModelIndex& index, const ShortcutNode* node);
    static void addPrefixSettingsAction(QMenu* menu, const QModelIndex& index, const ShortcutNode* node);
    static void addCreateMenu(QMenu* menu, const QModelIndex& index, ShortcutNode::Type type);
    static void showCreateShortcutDialog(QWidget* parentWidget, const QModelIndex& parentIndex = { });
    static void addOpenAction(QMenu* menu, const QModelIndex& index);
    static void addDeleteAction(QMenu* menu, const QModelIndexList& indexes, ShortcutNode::Type currentType);

    QSortFilterProxyModel* m_proxyModel;
    QTreeView* m_treeView;
};
}