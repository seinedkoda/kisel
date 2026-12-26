#include "shortcut_model.hpp"

#include <QDir>
#include <algorithm>
#include <functional>

#include "core/settings/app_settings.hpp"
#include "core/shortcuts/shortcut.hpp"

using namespace Qt::StringLiterals;
using namespace kisel;

NodeMimeData::NodeMimeData(QList<QPersistentModelIndex> idx)
    : indexes(std::move(idx))
{
}

ShortcutModel::ShortcutModel(QObject* parent)
    : QAbstractItemModel(parent)
    , m_desktopIcon(QIcon::fromTheme("user-desktop-symbolic"))
    , m_startMenuIcon(QIcon::fromTheme("start-here-symbolic"))
    , m_libraryIcon(":/icons/kisel-256x256.png")
    , m_folderIcon(QIcon::fromTheme("document-open-folder"))
{
    reload();
}

void ShortcutModel::reload()
{
    beginResetModel();
    buildRoot();
    endResetModel();
}

void ShortcutModel::buildRoot()
{
    m_root = std::make_unique<ShortcutNode>();

    m_desktopIndex = makeCategory(ShortcutNode::Type::Desktop, tr("Desktop"), false);
    m_startMenuIndex = makeCategory(ShortcutNode::Type::StartMenu, tr("Start menu"), false);
    m_libraryIndex = makeCategory(ShortcutNode::Type::Library, tr("Library"), true);
}

QModelIndex ShortcutModel::makeCategory(ShortcutNode::Type type, const QString& title, bool recursive)
{
    QDir dir;
    switch (type) {
    case ShortcutNode::Type::Desktop:
        dir = APP_SETTINGS->desktopShortcutsDir();
        break;
    case ShortcutNode::Type::StartMenu:
        dir = APP_SETTINGS->startMenuShortcutsDir();
        break;
    case ShortcutNode::Type::Library:
        dir = APP_SETTINGS->appShortcutsDir();
        break;
    default:
        qCritical() << "Not a suitable category for creation";
        return { };
    }

    ShortcutNode* categoryNode = m_root->makeCategory(type, title, dir);
    if (categoryNode == nullptr) {
        return { };
    }

    QSet<QString> alreadyAdded;
    addShortcutsFromDir(categoryNode, recursive, alreadyAdded);

    return index(categoryNode->row(), 0, { });
}

void ShortcutModel::addShortcutsFromDir(ShortcutNode* dirNode, bool recursive, QSet<QString>& alreadyAdded)
{
    const QDir dir(dirNode->path());
    if (!dir.exists()) {
        return;
    }

    // Checking for circular symlinks
    const QString canonicalPath = dir.canonicalPath();
    if (canonicalPath.isEmpty()) {
        return;
    }
    if (alreadyAdded.contains(canonicalPath)) {
        return;
    }
    alreadyAdded.insert(canonicalPath);

    const QStringList fileNames = dir.entryList({ "*.kisel.desktop"_L1 }, QDir::Files | QDir::Readable);
    for (const QString& fileName : fileNames) {
        dirNode->addShortcut(dir.filePath(fileName));
    }

    if (!recursive) {
        return;
    }

    // Subdirectories
    const QStringList subDirsNames = dir.entryList(QDir::Dirs | QDir::NoDotAndDotDot | QDir::Readable);

    for (const QString& subDirName : subDirsNames) {

        // Skip hidden directories
        if (subDirName.startsWith('.'_L1)) {
            continue;
        }

        ShortcutNode* subNode = dirNode->addFolder(dir.filePath(subDirName), subDirName);

        addShortcutsFromDir(subNode, true, alreadyAdded);
    }
}

ShortcutNode* ShortcutModel::node(const QModelIndex& index)
{
    return index.isValid()
        ? static_cast<ShortcutNode*>(index.internalPointer())
        : nullptr;
}

QModelIndex ShortcutModel::index(int row, int column, const QModelIndex& parent) const
{
    if (!hasIndex(row, column, parent)) {
        return { };
    }

    const ShortcutNode* parentNode = parent.isValid()
        ? static_cast<const ShortcutNode*>(parent.internalPointer())
        : m_root.get();

    ShortcutNode* child = parentNode->childAt(row);
    if (child == nullptr) {
        return { };
    }
    return createIndex(row, column, child);
}

QModelIndex ShortcutModel::parent(const QModelIndex& index) const
{
    if (!index.isValid()) {
        return { };
    }

    const auto* node = static_cast<const ShortcutNode*>(index.internalPointer());

    ShortcutNode* parentNode = node->parent();
    if ((parentNode == nullptr) || parentNode == m_root.get()) {
        return { };
    }

    return createIndex(parentNode->row(), 0, parentNode);
}

int ShortcutModel::rowCount(const QModelIndex& parent) const
{
    if (parent.column() > 0) {
        return 0;
    }

    const ShortcutNode* node = parent.isValid()
        ? static_cast<const ShortcutNode*>(parent.internalPointer())
        : m_root.get();

    return node->childCount();
}

int ShortcutModel::columnCount(const QModelIndex& parent) const
{
    Q_UNUSED(parent)
    return 1;
}

QVariant ShortcutModel::data(const QModelIndex& index, int role) const
{
    if (!index.isValid()) {
        return { };
    }

    const auto* node = static_cast<const ShortcutNode*>(index.internalPointer());

    switch (role) {
    case Qt::DisplayRole:
        return node->name();
    case Qt::DecorationRole:
        switch (node->type()) {
        case ShortcutNode::Type::Desktop:
            return m_desktopIcon;
        case ShortcutNode::Type::StartMenu:
            return m_startMenuIcon;
        case ShortcutNode::Type::Library:
            return m_libraryIcon;
        case ShortcutNode::Type::Folder:
            return m_folderIcon;
        case ShortcutNode::Type::Shortcut:
            return node->shortcut()->icon();
        default:
            return { };
        }
    default:
        return { };
    }
}

Qt::ItemFlags ShortcutModel::flags(const QModelIndex& index) const
{
    if (!index.isValid()) {
        return Qt::NoItemFlags;
    }

    Qt::ItemFlags flags = Qt::ItemIsEnabled | Qt::ItemIsSelectable;
    const auto* node = static_cast<const ShortcutNode*>(index.internalPointer());

    switch (node->type()) {
    case ShortcutNode::Type::Shortcut:
        flags |= Qt::ItemIsDragEnabled;
        break;
    case ShortcutNode::Type::Folder:
        flags |= Qt::ItemIsDragEnabled | Qt::ItemIsDropEnabled;
        break;
    case ShortcutNode::Type::Desktop:
    case ShortcutNode::Type::StartMenu:
    case ShortcutNode::Type::Library:
        flags |= Qt::ItemIsDropEnabled;
        break;
    default:
        break;
    }

    return flags;
}

Qt::DropActions ShortcutModel::supportedDropActions() const
{
    return Qt::MoveAction;
}

QStringList ShortcutModel::mimeTypes() const
{
    return { "application/x-kisel-shortcutnode"_L1 };
}

QMimeData* ShortcutModel::mimeData(const QModelIndexList& indexes) const
{
    if (indexes.isEmpty()) {
        return nullptr;
    }

    QSet<QModelIndex> selected;
    selected.reserve(indexes.size());
    for (const QModelIndex& idx : indexes) {
        if (idx.isValid() && idx.column() == 0) {
            selected.insert(idx);
        }
    }

    QList<QPersistentModelIndex> rows;
    rows.reserve(indexes.size());
    for (const QModelIndex& idx : indexes) {
        if (!idx.isValid() || idx.column() != 0) {
            continue;
        }

        const auto* node = static_cast<ShortcutNode*>(idx.internalPointer());
        if (node == nullptr) {
            continue;
        }

        // Only shortcuts and folders can be moved
        const ShortcutNode::Type type = node->type();
        if (type != ShortcutNode::Type::Shortcut && type != ShortcutNode::Type::Folder) {
            continue;
        }

        // Remove descendants if ancestor is selected
        bool ancestorSelected = false;
        for (QModelIndex p = idx.parent(); p.isValid(); p = p.parent()) {
            if (selected.contains(p)) {
                ancestorSelected = true;
                break;
            }
        }

        if (!ancestorSelected) {
            rows.append(QPersistentModelIndex(idx));
        }
    }

    if (rows.isEmpty()) {
        return nullptr;
    }

    auto* mime = new NodeMimeData(std::move(rows));
    mime->setData(mimeTypes().constFirst(), QByteArray());
    return mime;
}

bool ShortcutModel::dropMimeData(
    const QMimeData* data,
    Qt::DropAction action,
    int row, int column,
    const QModelIndex& parent)
{
    Q_UNUSED(column);

    if (action != Qt::MoveAction) {
        return false;
    }

    if (!parent.isValid()) {
        return false;
    }

    auto* destParent = static_cast<ShortcutNode*>(parent.internalPointer());
    if (destParent == nullptr) {
        return false;
    }
    const ShortcutNode::Type destType = destParent->type();
    if (destType == ShortcutNode::Type::Shortcut) {
        return false;
    }

    const QDir destDir(destParent->path());
    const QString destCanonical = destDir.canonicalPath();

    const auto* nodeMime = qobject_cast<const NodeMimeData*>(data);
    if (nodeMime == nullptr) {
        return false;
    }

    QList<ShortcutNode*> sourceNodes;
    sourceNodes.reserve(nodeMime->indexes.size());
    for (const QPersistentModelIndex& pidx : nodeMime->indexes) {
        if (!pidx.isValid()) {
            continue;
        }
        if (ShortcutNode* n = node(QModelIndex(pidx))) {
            sourceNodes.append(n);
        }
    }
    if (sourceNodes.isEmpty()) {
        return false;
    }

    int destRow = (row < 0) ? destParent->childCount() : row;

    bool anyMoved = false;
    for (ShortcutNode* sourceNode : sourceNodes) {
        if (sourceNode->parent() == nullptr) {
            continue;
        }

        const QFileInfo sourceFileInfo(sourceNode->path());
        if (!sourceFileInfo.exists()) {
            continue;
        }

        if (sourceFileInfo.isDir()) {
            const QString sourceCanonical = sourceFileInfo.canonicalFilePath();
            if (destCanonical == sourceCanonical || destCanonical.startsWith(sourceCanonical % '/'_L1)) {
                continue;
            }

            if (destType == ShortcutNode::Type::Desktop || destType == ShortcutNode::Type::StartMenu) {
                continue;
            }
        }

        const QModelIndex sourceParent = indexOf(sourceNode->parent());
        const int sourceRow = sourceNode->row();
        const bool fromSameParentAbove = (sourceNode->parent() == destParent && sourceRow < destRow);

        if (!moveRows(sourceParent, sourceRow, 1, parent, destRow)) {
            continue;
        }

        anyMoved = true;

        // Adjusting destRow for the next iteration
        if (!fromSameParentAbove) {
            ++destRow;
        }
    }

    return anyMoved;
}

bool ShortcutModel::moveRows(const QModelIndex& sourceParent, int sourceRow, int count,
    const QModelIndex& destParent, int destRow)
{
    if (sourceRow < 0 || count <= 0 || destRow < 0) {
        return false;
    }

    ShortcutNode* sourceParentNode = node(sourceParent);
    ShortcutNode* destParentNode = node(destParent);
    if (sourceParentNode == nullptr || destParentNode == nullptr
        || destParentNode->type() == ShortcutNode::Type::Shortcut) {
        return false;
    }

    if (sourceRow + count > sourceParentNode->childCount()
        || destRow > destParentNode->childCount()) {
        return false;
    }

    ShortcutNode* sourceNode = sourceParentNode->childAt(sourceRow);
    if (sourceNode == nullptr) {
        return false;
    }

    const QString sourcePath = sourceNode->path();
    const QString destPath = QDir(destParentNode->path()).filePath(QFileInfo(sourcePath).fileName());

    const bool sameParent = (sourceParentNode == destParentNode);

    if (!sameParent && QFileInfo::exists(destPath)) {
        return false;
    }

    if (!beginMoveRows(sourceParent, sourceRow, sourceRow + count - 1, destParent, destRow)) {
        return false;
    }

    if (!sameParent && !QFile::rename(sourcePath, destPath)) {
        endMoveRows();
        return false;
    }

    std::vector<std::unique_ptr<ShortcutNode>> moved;
    moved.reserve(static_cast<size_t>(count));
    for (int i = 0; i < count; ++i) {
        moved.push_back(sourceParentNode->takeChild(sourceRow));
    }

    int insertAt = destRow;
    if (sameParent && destRow > sourceRow) {
        insertAt -= count;
    }

    destParentNode->insertChildren(insertAt, std::move(moved));

    if (!sameParent) {
        ShortcutNode* movedNode = destParentNode->childAt(insertAt);
        if (movedNode != nullptr) {
            movedNode->setPath(destPath);
        }
    }

    endMoveRows();
    return true;
}

QModelIndex ShortcutModel::indexOf(ShortcutNode* node) const
{
    if ((node == nullptr) || node == m_root.get()) {
        return { };
    }

    return index(node->row(), 0, indexOf(node->parent()));
}

bool ShortcutModel::removeNodes(const QModelIndexList& indexes)
{
    if (indexes.isEmpty()) {
        return false;
    }

    QSet<QModelIndex> selected;
    selected.reserve(indexes.size());
    for (const QModelIndex& idx : indexes) {
        if (idx.isValid() && idx.column() == 0) {
            selected.insert(idx);
        }
    }

    QList<ShortcutNode*> nodes;
    QSet<ShortcutNode*> seenNodes;
    nodes.reserve(indexes.size());
    for (const QModelIndex& idx : indexes) {
        if (!idx.isValid() || idx.column() != 0) {
            continue;
        }

        ShortcutNode* n = node(idx);
        if (n == nullptr) {
            continue;
        }
        if (n->type() != ShortcutNode::Type::Shortcut && n->type() != ShortcutNode::Type::Folder) {
            continue;
        }

        bool ancestorSelected = false;
        for (QModelIndex p = idx.parent(); p.isValid(); p = p.parent()) {
            if (selected.contains(p)) {
                ancestorSelected = true;
                break;
            }
        }
        if (!ancestorSelected && !seenNodes.contains(n)) {
            seenNodes.insert(n);
            nodes.append(n);
        }
    }

    if (nodes.isEmpty()) {
        return false;
    }

    QList<ShortcutNode*> removed;
    removed.reserve(nodes.size());
    for (ShortcutNode* n : nodes) {
        const QString path = n->path();
        const QFileInfo fileInfo(path);
        if (!fileInfo.exists()) {
            continue;
        }

        bool ok = false;
        if (fileInfo.isDir()) {
            ok = QDir(path).removeRecursively();
        } else {
            ok = QFile::remove(path);
        }
        if (ok) {
            removed.append(n);
        }
    }

    if (removed.isEmpty()) {
        return false;
    }

    std::ranges::sort(removed, [](const ShortcutNode* a, const ShortcutNode* b) {
        if (a->parent() != b->parent()) {
            return std::less<const ShortcutNode*> { }(a->parent(), b->parent());
        }
        return a->row() > b->row();
    });

    for (ShortcutNode* n : std::as_const(removed)) {
        ShortcutNode* parentNode = n->parent();
        const int row = n->row();

        beginRemoveRows(indexOf(parentNode), row, row);
        parentNode->takeChild(row); // to be removed with the unique_ptr
        endRemoveRows();
    }

    return true;
}

QModelIndex ShortcutModel::desktopIndex() const
{
    return m_desktopIndex;
}

QModelIndex ShortcutModel::startMenuIndex() const
{
    return m_startMenuIndex;
}

QModelIndex ShortcutModel::libraryIndex() const
{
    return m_libraryIndex;
}

QModelIndex ShortcutModel::createFolder(const QModelIndex& parent, const QString& name)
{
    ShortcutNode* parentNode = node(parent);
    if (parentNode == nullptr) {
        return { };
    }

    if (parentNode->type() == ShortcutNode::Type::Shortcut
        || parentNode->type() == ShortcutNode::Type::Desktop
        || parentNode->type() == ShortcutNode::Type::StartMenu) {
        return { };
    }

    const QString trimmed = name.trimmed();
    if (trimmed.isEmpty()
        || trimmed.contains('/'_L1)
        || trimmed.contains('\\'_L1)
        || trimmed == "."_L1
        || trimmed == ".."_L1) {
        return { };
    }

    const QDir parentDir(parentNode->path());
    const QString folderPath = parentDir.filePath(trimmed);

    if (!QFileInfo::exists(folderPath) && !parentDir.mkpath(trimmed)) {
        qCritical() << "Failed to create a directory for shortcuts:" << folderPath;
        return { };
    }

    const int insertRow = parentNode->childCount();

    beginInsertRows(parent, insertRow, insertRow);
    ShortcutNode* newFolder = parentNode->addFolder(folderPath, trimmed);
    endInsertRows();

    return index(newFolder->row(), 0, parent);
}

bool ShortcutModel::renameFolder(const QModelIndex& index, const QString& newName)
{
    const QString trimmed = newName.trimmed();
    if (trimmed.isEmpty()
        || trimmed.contains('/'_L1)
        || trimmed.contains('\\'_L1)
        || trimmed == "."_L1
        || trimmed == ".."_L1) {
        return false;
    }

    ShortcutNode* shortcutNode = node(index);
    if (shortcutNode == nullptr || shortcutNode->type() != ShortcutNode::Type::Folder) {
        return false;
    }

    const QString newPath = QFileInfo(shortcutNode->path()).dir().filePath(trimmed);
    if (newPath == shortcutNode->path()) {
        return true;
    }
    if (QFileInfo::exists(newPath)) {
        return false;
    }
    if (!QDir().rename(shortcutNode->path(), newPath)) {
        return false;
    }

    shortcutNode->setPath(newPath);

    emit dataChanged(index, index, { Qt::DisplayRole });
    return true;
}

QModelIndex ShortcutModel::saveShortcut(Shortcut shortcut, const QModelIndex& parent)
{
    ShortcutNode* parentNode = node(parent);

    if ((parentNode == nullptr) || (parentNode->type() == ShortcutNode::Type::Shortcut)) {
        return { };
    }

    const QString name = shortcut.name().trimmed();
    if (name.isEmpty() || name == "."_L1 || name == ".."_L1
        || name.contains('/'_L1) || name.contains('\\'_L1)) {
        return { };
    }
    for (const QChar ch : name) {
        if (ch.unicode() < 0x20 || ch.unicode() == 0x7F) {
            return { };
        }
    }
    shortcut.setName(name);

    const QString fileName = name % ".kisel.desktop"_L1;
    const QDir destDir(parentNode->path());
    const QString destPath = destDir.filePath(fileName);
    if (QFileInfo::exists(destPath)) {
        return { };
    }
    if (!destDir.exists() && !destDir.mkpath("."_L1)) {
        return { };
    }
    shortcut.setPath(destPath);

    if (!shortcut.save()) {
        return { };
    }

    const int insertRow = parentNode->childCount();
    beginInsertRows(parent, insertRow, insertRow);
    ShortcutNode* newNode = parentNode->addShortcut(destPath);
    endInsertRows();

    if (newNode == nullptr) {
        return { };
    }
    return index(newNode->row(), 0, parent);
}
