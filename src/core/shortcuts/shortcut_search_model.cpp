#include "shortcut_search_model.hpp"

#include "core/appsystem/app_system.hpp"

using namespace Qt::StringLiterals;
using namespace kisel;

ShortcutSearchModel::ShortcutSearchModel(QObject* parent)
    : QAbstractListModel(parent)
    , m_shortcutModel(SHORTCUT_MODEL)
{
    connect(m_shortcutModel, &QAbstractItemModel::modelReset, this, [this] { setFilter(m_filter); });
    connect(m_shortcutModel, &QAbstractItemModel::rowsInserted, this, [this] { setFilter(m_filter); });
    connect(m_shortcutModel, &QAbstractItemModel::rowsRemoved, this, [this] { setFilter(m_filter); });
    connect(m_shortcutModel, &QAbstractItemModel::rowsMoved, this, [this] { setFilter(m_filter); });
    connect(m_shortcutModel, &QAbstractItemModel::layoutChanged, this, [this] { setFilter(m_filter); });
    connect(m_shortcutModel, &QAbstractItemModel::dataChanged, this, [this] { setFilter(m_filter); });
}

int ShortcutSearchModel::rowCount(const QModelIndex& parent) const
{
    if (parent.isValid()) {
        return 0;
    }

    return static_cast<int>(m_results.count());
}

QVariant ShortcutSearchModel::data(const QModelIndex& index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_results.size()) {
        return { };
    }

    const QModelIndex sourceIndex = m_results.at(index.row());

    switch (role) {
    case Qt::DisplayRole: {
        const QString name = sourceIndex.data(Qt::DisplayRole).toString();
        const QString path = pathOf(sourceIndex.parent());
        return path.isEmpty() ? name : QStringLiteral("%1 – %2").arg(name, path);
    }
    case Qt::DecorationRole:
        return sourceIndex.data(Qt::DecorationRole);
    case Qt::ToolTipRole:
        return pathOf(sourceIndex);
    default:
        return sourceIndex.data(role);
    }
}

void ShortcutSearchModel::setFilter(const QString& text)
{
    beginResetModel();
    m_filter = text;
    m_results.clear();

    if (!text.isEmpty()) {
        collectMatches(QModelIndex(), text);
    }

    endResetModel();
}

QModelIndex ShortcutSearchModel::sourceIndex(int row) const
{
    if (row < 0 || row >= m_results.size()) {
        return { };
    }

    return QModelIndex(m_results.at(row)); // QPersistentModelIndex -> QModelIndex
}

void ShortcutSearchModel::collectMatches(const QModelIndex& parent, const QString& text)
{
    const int rows = m_shortcutModel->rowCount(parent);
    for (int r = 0; r < rows; ++r) {
        const QModelIndex idx = m_shortcutModel->index(r, 0, parent);

        const QString name = idx.data(Qt::DisplayRole).toString();
        if (name.contains(text, Qt::CaseInsensitive)) {
            m_results.append(QPersistentModelIndex(idx));
        }

        if (m_shortcutModel->rowCount(idx) > 0) {
            collectMatches(idx, text);
        }
    }
}

QString ShortcutSearchModel::pathOf(const QModelIndex& index)
{
    QStringList parts;
    for (QModelIndex p = index; p.isValid(); p = p.parent()) {
        parts.prepend(p.data(Qt::DisplayRole).toString());
    }
    return parts.join(" / "_L1);
}
