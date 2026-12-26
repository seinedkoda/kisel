#include "proton_model.hpp"

#include <QIcon>
#include <algorithm>
#include <ranges>

#include "core/settings/app_settings.hpp"

using namespace Qt::StringLiterals;
using namespace kisel;

ProtonModel::ProtonModel(QObject* parent)
    : QAbstractListModel(parent)
{
    reload();
}

void ProtonModel::reload()
{
    beginResetModel();

    m_protons.clear();

    for (const auto& protonsDir : PROTONS_DIR_LIST) {
        if (!protonsDir.exists()) {
            continue;
        }

        const auto entryInfoList = protonsDir.entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot | QDir::Readable);

        for (const auto& fileInfo : entryInfoList) {
            const QString path = fileInfo.absoluteFilePath();
            if (QDir(path).exists("proton"_L1)) {
                createFromPath(path);
            }
        }
    }

    endResetModel();
}

int ProtonModel::rowCount(const QModelIndex& parent) const
{
    Q_UNUSED(parent)
    return static_cast<int>(m_protons.size());
}

Qt::ItemFlags ProtonModel::flags(const QModelIndex& index) const
{
    if (!index.isValid()) {
        return Qt::NoItemFlags;
    }

    return Qt::ItemIsEnabled | Qt::ItemIsSelectable;
}

QVariant ProtonModel::data(const QModelIndex& index, int role) const
{
    if (!index.isValid()) {
        return { };
    }

    int column = index.column();
    const Proton& proton = m_protons.at(index.row());

    switch (role) {
    case Qt::DisplayRole:
        return proton.name();
    case Qt::DecorationRole:
        return proton.icon();
    default:
        return { };
    }
}

QModelIndex ProtonModel::add(std::unique_ptr<Proton> proton)
{
    if (!proton) {
        return { };
    }

    const int row = static_cast<int>(m_protons.size());

    beginInsertRows({ }, row, row);
    m_protons.push_back(std::move(*proton));
    proton.reset();
    endInsertRows();

    return index(row, 0, { });
}

Proton* ProtonModel::createFromPath(const QString& path)
{
    const int row = static_cast<int>(m_protons.size());

    beginInsertRows({ }, row, row);
    Proton& created = m_protons.emplace_back(path);
    endInsertRows();

    return &created;
}

void ProtonModel::removeIndexes(const QModelIndexList& indexes)
{
    std::vector<int> rows;
    rows.reserve(indexes.count());
    for (const QModelIndex& idx : indexes) {
        if (!idx.isValid()) {
            continue;
        }
        if (idx.row() >= 0 && std::cmp_less(idx.row(), m_protons.size())) {
            rows.push_back(idx.row());
        }
    }

    std::ranges::sort(rows);
    rows.erase(std::ranges::unique(rows).begin(), rows.end());

    for (int row : std::views::reverse(rows)) {
        QDir protonDir = m_protons.at(static_cast<size_t>(row)).dir();
        if (protonDir.exists() && !protonDir.removeRecursively()) {
            continue;
        }

        beginRemoveRows({ }, row, row);
        m_protons.erase(m_protons.begin() + row);
        endRemoveRows();
    }
}

const Proton* ProtonModel::protonAtRow(int row) const
{
    if (row >= 0 && std::cmp_less(row, m_protons.size())) {
        return &m_protons.at(row);
    }

    return nullptr;
}

int ProtonModel::indexOfPath(QStringView protonPath) const
{
    if (protonPath.isEmpty()) {
        return -1;
    }

    auto it = std::ranges::find(m_protons, protonPath, [](const Proton& proton) {
        return proton.path();
    });

    if (it == m_protons.end()) {
        return -1;
    }

    return static_cast<int>(std::distance(m_protons.begin(), it));
}

QString ProtonModel::pathAtRow(int row) const
{
    if (row >= 0 && std::cmp_less(row, m_protons.size())) {
        return m_protons.at(row).path();
    }

    return { };
}

QString ProtonModel::defaultProtonPath() const
{
    QString defaultProtonPath = APP_SETTINGS->getProtonPath();
    if (!defaultProtonPath.isEmpty() && Proton::isValid(defaultProtonPath)) {
        return defaultProtonPath;
    }

    if (!m_protons.empty()) {
        return m_protons.front().path();
    }

    return { };
}
