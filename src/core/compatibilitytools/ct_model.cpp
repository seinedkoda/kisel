#include "ct_model.hpp"

#include <QIcon>
#include <algorithm>
#include <ranges>

#include "core/settings/app_settings.hpp"

using namespace Qt::StringLiterals;
using namespace kisel;

CtModel::CtModel(QObject* parent)
    : QAbstractListModel(parent)
{
    reload();
}

void CtModel::reload()
{
    beginResetModel();

    m_cts.clear();

    for (const auto& ctsDir : CTS_DIR_LIST) {
        if (!ctsDir.exists()) {
            continue;
        }

        const auto entryInfoList = ctsDir.entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot | QDir::Readable);

        for (const auto& fileInfo : entryInfoList) {
            const QString path = fileInfo.absoluteFilePath();
            if (QDir(path).exists("proton"_L1)) {
                createFromPath(path);
            }
        }
    }

    endResetModel();
}

int CtModel::rowCount(const QModelIndex& parent) const
{
    Q_UNUSED(parent)
    return static_cast<int>(m_cts.size());
}

Qt::ItemFlags CtModel::flags(const QModelIndex& index) const
{
    if (!index.isValid()) {
        return Qt::NoItemFlags;
    }

    return Qt::ItemIsEnabled | Qt::ItemIsSelectable;
}

QVariant CtModel::data(const QModelIndex& index, int role) const
{
    if (!index.isValid()) {
        return { };
    }

    int column = index.column();
    const Ct& ct = m_cts.at(index.row());

    switch (role) {
    case Qt::DisplayRole:
        return ct.name();
    case Qt::DecorationRole:
        return ct.icon();
    default:
        return { };
    }
}

QModelIndex CtModel::add(std::unique_ptr<Ct> ct)
{
    if (!ct) {
        return { };
    }

    const int row = static_cast<int>(m_cts.size());

    beginInsertRows({ }, row, row);
    m_cts.push_back(std::move(*ct));
    ct.reset();
    endInsertRows();

    return index(row, 0, { });
}

Ct* CtModel::createFromPath(const QString& path)
{
    const int row = static_cast<int>(m_cts.size());

    beginInsertRows({ }, row, row);
    Ct& created = m_cts.emplace_back(path);
    endInsertRows();

    return &created;
}

void CtModel::removeIndexes(const QModelIndexList& indexes)
{
    std::vector<int> rows;
    rows.reserve(indexes.count());
    for (const QModelIndex& idx : indexes) {
        rows.push_back(idx.row());
    }

    std::ranges::sort(rows);

    for (int row : std::views::reverse(rows)) {
        QDir ctDir = m_cts.at(row).dir();
        if (ctDir.exists() && !ctDir.removeRecursively()) {
            continue;
        }

        beginRemoveRows({ }, row, row);
        m_cts.erase(m_cts.begin() + row);
        endRemoveRows();
    }
}

const Ct* CtModel::ctAtRow(int row) const
{
    if (row >= 0 && std::cmp_less(row, m_cts.size())) {
        return &m_cts.at(row);
    }

    return nullptr;
}

int CtModel::indexOfPath(QStringView ctPath) const
{
    if (ctPath.isEmpty()) {
        return -1;
    }

    auto it = std::ranges::find(m_cts, ctPath, [](const Ct& ct) {
        return ct.path();
    });

    if (it == m_cts.end()) {
        return -1;
    }

    return static_cast<int>(std::distance(m_cts.begin(), it));
}

QString CtModel::pathAtRow(int row) const
{
    if (row >= 0 && std::cmp_less(row, m_cts.size())) {
        return m_cts.at(row).path();
    }

    return { };
}

QString CtModel::defaultCtPath() const
{
    QString defaultCtPath = APP_SETTINGS->getCtPath();
    if (!defaultCtPath.isEmpty() && QFileInfo::exists(defaultCtPath)) {
        return defaultCtPath;
    }

    if (!m_cts.empty()) {
        return m_cts.front().path();
    }

    return { };
}
