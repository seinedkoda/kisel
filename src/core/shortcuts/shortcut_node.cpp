#include "shortcut_node.hpp"

#include <QDir>
#include <utility>

using namespace Qt::StringLiterals;
using namespace kisel;

ShortcutNode::ShortcutNode(std::unique_ptr<Shortcut> shortcut, ShortcutNode* parent)
    : m_type(Type::Shortcut)
    , m_path(shortcut ? shortcut->path() : QString())
    , m_name(shortcut ? shortcut->name() : QString())
    , m_shortcut(std::move(shortcut))
    , m_parent(parent)
    , m_row(parent->childCount())
{
}

ShortcutNode::ShortcutNode(const QDir& dir, QString name, ShortcutNode* parent, Type type)
    : m_path(dir.absolutePath())
    , m_name(name.isEmpty() ? dir.dirName() : std::move(name))
    , m_type(type)
    , m_parent(parent)
    , m_row(parent->childCount())
{
}

void ShortcutNode::setPath(const QString& newPath)
{
    const QString oldPath = m_path;
    if (oldPath == newPath) {
        return;
    }

    m_path = newPath;

    if (m_type == Type::Shortcut) {
        if (m_shortcut) {
            m_shortcut->setPath(newPath);
        }
        return;
    }

    m_name = QDir(newPath).dirName();

    // Recursively recalculate all descendants
    const QString oldPrefix = oldPath % '/'_L1;
    const QString newPrefix = newPath % '/'_L1;

    for (auto& child : m_children) {
        if (child->type() == Type::Shortcut) {
            if (Shortcut* childShortcut = child->shortcut()) {
                const QString oldChildPath = childShortcut->path();
                if (oldChildPath.startsWith(oldPrefix)) {
                    const QString newChildPath = newPrefix + oldChildPath.mid(oldPrefix.size());
                    child->setPath(newChildPath);
                }
            }
        } else if (child->type() == Type::Folder
            && child->path().startsWith(oldPrefix)) {
            const QString newChildPath = newPrefix + child->path().mid(oldPrefix.size());
            child->setPath(newChildPath);
        }
    }
}

QString ShortcutNode::path() const
{
    return m_path;
}

QString ShortcutNode::name() const
{
    if (m_type == Type::Shortcut) {
        return m_shortcut->name();
    }
    return m_name;
}

ShortcutNode::Type ShortcutNode::type() const
{
    return m_type;
}

Shortcut* ShortcutNode::shortcut() const
{
    return m_shortcut.get();
}

void ShortcutNode::setParent(ShortcutNode* parent)
{
    m_parent = parent;
}

ShortcutNode* ShortcutNode::parent() const
{
    return m_parent;
}

void ShortcutNode::setRow(int row)
{
    m_row = row;
}

int ShortcutNode::row() const
{
    return m_row;
}

int ShortcutNode::childCount() const
{
    return static_cast<int>(m_children.size());
}

ShortcutNode* ShortcutNode::childAt(int row) const
{
    if (m_type == Type::Shortcut) {
        qCritical() << "A shortcut cannot have children";
        return nullptr;
    }
    if (row < 0 || row >= childCount()) {
        return nullptr;
    }
    return m_children.at(static_cast<size_t>(row)).get();
}

const std::vector<std::unique_ptr<ShortcutNode>>& ShortcutNode::children() const
{
    return m_children;
}

void ShortcutNode::insertChildren(int row, std::vector<std::unique_ptr<ShortcutNode>> children)
{
    if (children.empty()) {
        return;
    }

    row = qBound(0, row, static_cast<int>(m_children.size()));

    for (auto& c : children) {
        c->setParent(this);
        m_children.insert(m_children.begin() + row, std::move(c));
        ++row;
    }

    // Update rows
    for (int i = 0; std::cmp_less(i, m_children.size()); ++i) {
        m_children.at(static_cast<size_t>(i))->setRow(i);
    }
}

std::unique_ptr<ShortcutNode> ShortcutNode::takeChild(int row)
{
    if (row < 0 || std::cmp_greater_equal(row, m_children.size())) {
        return nullptr;
    }

    std::unique_ptr<ShortcutNode> child = std::move(m_children.at(static_cast<size_t>(row)));
    m_children.erase(m_children.begin() + row);
    for (int i = row; std::cmp_less(i, m_children.size()); ++i) {
        m_children.at(static_cast<size_t>(i))->setRow(i);
    }

    if (child) {
        child->setParent(nullptr);
    }

    return child;
}

ShortcutNode* ShortcutNode::makeCategory(Type type, const QString& name, const QDir& dir)
{
    if (m_type != Type::Root) {
        qCritical() << "Categories are allowed only for Root";
        return nullptr;
    }

    auto node = std::make_unique<ShortcutNode>(dir, name, this, type);
    ShortcutNode* rawNode = node.get();

    std::vector<std::unique_ptr<ShortcutNode>> one;
    one.push_back(std::move(node));
    insertChildren(static_cast<int>(m_children.size()), std::move(one));

    return rawNode;
}

ShortcutNode* ShortcutNode::addFolder(const QDir& dir, const QString& name)
{
    if (m_type == Type::Shortcut) {
        qCritical() << "A shortcut cannot contain folder";
        return nullptr;
    }

    auto node = std::make_unique<ShortcutNode>(dir, name, this, Type::Folder);
    ShortcutNode* rawNode = node.get();

    std::vector<std::unique_ptr<ShortcutNode>> one;
    one.push_back(std::move(node));
    insertChildren(static_cast<int>(m_children.size()), std::move(one));

    return rawNode;
}

ShortcutNode* ShortcutNode::addShortcut(const QString& path)
{
    if (m_type == Type::Shortcut) {
        qCritical() << "A shortcut cannot contain another shortcut";
        return nullptr;
    }

    auto node = std::make_unique<ShortcutNode>(
        std::make_unique<Shortcut>(path), this);
    ShortcutNode* rawNode = node.get();

    std::vector<std::unique_ptr<ShortcutNode>> one;
    one.push_back(std::move(node));
    insertChildren(static_cast<int>(m_children.size()), std::move(one));

    return rawNode;
}

bool ShortcutNode::isEditable() const
{
    return m_type == Type::Shortcut || m_type == Type::Folder;
}
