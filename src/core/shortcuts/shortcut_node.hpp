#pragma once

#include <QString>
#include <QMimeData>

#include "shortcut.hpp"

namespace kisel {
class NodeMimeData : public QMimeData {
    Q_OBJECT

public:
    explicit NodeMimeData(QList<QPersistentModelIndex> idx);

    const QList<QPersistentModelIndex> indexes;
};

class ShortcutNode {
public:
    enum class Type {
        Root,
        Desktop,
        StartMenu,
        Library,
        Folder,
        Shortcut,
    };

    explicit ShortcutNode() = default;
    explicit ShortcutNode(std::unique_ptr<Shortcut> shortcut, ShortcutNode* parent = nullptr);
    explicit ShortcutNode(
        const QDir& dir,
        QString name = "",
        ShortcutNode* parent = nullptr,
        Type type = ShortcutNode::Type::Folder);

    void setPath(const QString& newPath);
    [[nodiscard]] QString path() const;
    [[nodiscard]] QString name() const;
    [[nodiscard]] Type type() const;
    [[nodiscard]] Shortcut* shortcut() const;
    void setParent(ShortcutNode* parent);
    [[nodiscard]] ShortcutNode* parent() const;
    void setRow(int row);
    [[nodiscard]] int row() const;
    [[nodiscard]] int childCount() const;
    [[nodiscard]] ShortcutNode* childAt(int row) const;
    [[nodiscard]] const std::vector<std::unique_ptr<ShortcutNode>>& children() const;
    void insertChildren(int row, std::vector<std::unique_ptr<ShortcutNode>> children);
    std::unique_ptr<ShortcutNode> takeChild(int row);
    ShortcutNode* makeCategory(Type type, const QString& name, const QDir& dir);
    ShortcutNode* addFolder(const QDir& dir, const QString& name);
    ShortcutNode* addShortcut(const QString& path);
    [[nodiscard]] bool isEditable() const;

private:
    QString m_path = "";
    QString m_name = "";
    Type m_type = ShortcutNode::Type::Root;
    std::unique_ptr<Shortcut> m_shortcut = nullptr;
    ShortcutNode* m_parent = nullptr;
    int m_row = -1;
    std::vector<std::unique_ptr<ShortcutNode>> m_children;
};
}