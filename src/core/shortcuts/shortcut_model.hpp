#pragma once

#include <QAbstractItemModel>

#include "core/shortcuts/shortcut_node.hpp"

namespace kisel {
enum ShortcutLocation {
    Desktop = 0x1,
    Menu = 0x2,
    Library = 0x4,
};
Q_DECLARE_FLAGS(ShortcutLocations, ShortcutLocation)

class ShortcutModel : public QAbstractItemModel {
    Q_OBJECT

public:
    explicit ShortcutModel(QObject* parent = nullptr);

    [[nodiscard]] QModelIndex index(int row, int column, const QModelIndex& parent) const override;
    [[nodiscard]] QModelIndex parent(const QModelIndex& index) const override;
    [[nodiscard]] int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    [[nodiscard]] int columnCount(const QModelIndex& parent = QModelIndex()) const override;
    [[nodiscard]] QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    [[nodiscard]] Qt::ItemFlags flags(const QModelIndex& index) const override;
    [[nodiscard]] Qt::DropActions supportedDropActions() const override;
    [[nodiscard]] QStringList mimeTypes() const override;
    [[nodiscard]] QMimeData* mimeData(const QModelIndexList& indexes) const override;
    bool dropMimeData(const QMimeData* data, Qt::DropAction action, int row, int column, const QModelIndex& parent) override;
    bool moveRows(const QModelIndex& sourceParent, int sourceRow, int count,
        const QModelIndex& destParent, int destChild) override;

    void reload();
    static ShortcutNode* node(const QModelIndex& index);
    bool removeNodes(const QModelIndexList& indexes);
    [[nodiscard]] QModelIndex desktopIndex() const;
    [[nodiscard]] QModelIndex startMenuIndex() const;
    [[nodiscard]] QModelIndex libraryIndex() const;
    QModelIndex createFolder(const QModelIndex& parent, const QString& name);
    bool renameFolder(const QModelIndex& index, const QString& newName);
    QModelIndex saveShortcut(Shortcut shortcut, const QModelIndex& parent);

private:
    void buildRoot();
    QModelIndex makeCategory(ShortcutNode::Type type, const QString& title, bool recursive);
    void addShortcutsFromDir(ShortcutNode* dirNode, bool recursive, QSet<QString>& alreadyAdded);
    QModelIndex indexOf(ShortcutNode* node) const;

    std::unique_ptr<ShortcutNode> m_root;
    QModelIndex m_desktopIndex;
    QModelIndex m_startMenuIndex;
    QModelIndex m_libraryIndex;
    QIcon m_desktopIcon;
    QIcon m_startMenuIcon;
    QIcon m_libraryIcon;
    QIcon m_folderIcon;
};
}