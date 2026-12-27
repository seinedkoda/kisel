#include "prefix_model.hpp"

#include <QRegularExpression>
#include <algorithm>

#include "core/settings/app_settings.hpp"

using namespace Qt::StringLiterals;
using namespace kisel;

SharedPrefixModel::SharedPrefixModel(QObject* parent)
    : QAbstractListModel(parent)
{
    reload();
}

void SharedPrefixModel::reload()
{
    beginResetModel();

    m_prefixes.clear();

    m_prefixesDir = APP_SETTINGS->getPrefixesPath();
    const QStringList dirNameList = m_prefixesDir.entryList(QDir::Dirs | QDir::NoDotAndDotDot | QDir::Readable);

    for (const QString& dirName : dirNameList) {
        addFromName(dirName);
    }

    endResetModel();

    if (m_prefixes.empty()) {
        createFromName(APP_SETTINGS->getDefaultSharedPrefixName());
    }
}

bool SharedPrefixModel::containsName(QStringView name)
{
    return std::ranges::any_of(m_prefixes, [&name](const QString& prefixName) { return prefixName == name; }, &Prefix::name);
}

void SharedPrefixModel::addFromName(const QString& prefixName)
{
    Prefix prefix(prefixPath(prefixName));

    int insertPos = rowCount();
    beginInsertRows(QModelIndex(), insertPos, insertPos);
    m_prefixes.insert(m_prefixes.begin() + insertPos, std::move(prefix));
    endInsertRows();
}

Prefix* SharedPrefixModel::createFromName(const QString& prefixName)
{
    const QString trimmed = prefixName.trimmed();
    if (trimmed.isEmpty() || trimmed.contains('/'_L1) || trimmed.contains('\\'_L1)
        || trimmed == "."_L1 || trimmed == ".."_L1 || containsName(trimmed)) {
        return nullptr;
    }

    Prefix prefix(prefixPath(trimmed));
    if (!prefix.makeMinimalFiles()) {
        return nullptr;
    }

    int insertPos = rowCount();
    beginInsertRows(QModelIndex(), insertPos, insertPos);
    auto prefixIt = m_prefixes.insert(m_prefixes.begin() + insertPos, std::move(prefix));
    endInsertRows();
    return &*prefixIt;
}

QString SharedPrefixModel::renamePrefix(const QModelIndex& index, const QString& newName)
{
    Prefix* prefix = prefixAtRow(index.row());
    if (prefix == nullptr) {
        return { };
    }

    const QString trimmed = newName.trimmed();
    if (trimmed == prefix->name()) {
        return prefix->path();
    }
    if (!isValidPrefixName(trimmed)) {
        return { };
    }

    QString newPath = QFileInfo(prefix->path()).dir().filePath(trimmed);
    if (QFileInfo::exists(newPath)) {
        return { };
    }
    if (!QDir().rename(prefix->path(), newPath)) {
        return { };
    }

    prefix->setPath(newPath);

    emit dataChanged(index, index, { Qt::DisplayRole });
    return newPath;
}

QModelIndex SharedPrefixModel::indexOf(const Prefix& prefix) const
{
    auto it = std::ranges::find(m_prefixes, prefix.path(), &Prefix::path);
    if (it == m_prefixes.end()) {
        return { };
    }
    int row = static_cast<int>(std::distance(m_prefixes.begin(), it));
    return createIndex(row, 0);
}

QString SharedPrefixModel::pathAtRow(int row) const
{
    if (row >= 0 && std::cmp_less(row, m_prefixes.size())) {
        return m_prefixes.at(row).path();
    }

    return { };
}

QString SharedPrefixModel::prefixPath(const QString& name) const
{
    return m_prefixesDir.filePath(name);
}

QString SharedPrefixModel::defaultPrefixPath() const
{
    return prefixPath(APP_SETTINGS->getDefaultSharedPrefixName());
}

int SharedPrefixModel::rowCount(const QModelIndex& parent) const
{
    Q_UNUSED(parent)
    return static_cast<int>(m_prefixes.size());
}

Qt::ItemFlags SharedPrefixModel::flags(const QModelIndex& index) const
{
    if (!index.isValid()) {
        return Qt::NoItemFlags;
    }

    return Qt::ItemIsEnabled | Qt::ItemIsSelectable;
}

QVariant SharedPrefixModel::data(const QModelIndex& index, int role) const
{
    int row = index.row();
    if (!index.isValid() || row < 0 || std::cmp_greater_equal(row, m_prefixes.size())) {
        return { };
    }

    const Prefix& prefix = m_prefixes.at(row);

    if (role == Qt::DisplayRole) {
        return prefix.name();
    }

    return { };
}

bool SharedPrefixModel::removeRows(int row, int count, const QModelIndex& parent)
{
    Q_UNUSED(parent)
    if (row < 0 || count <= 0 || std::cmp_greater_equal(row, m_prefixes.size())) {
        return false;
    }

    const int end = std::min(row + count, static_cast<int>(m_prefixes.size()));
    for (int i = row; i < end; ++i) {
        QDir dir = m_prefixes.at(static_cast<size_t>(i)).dir();
        if (dir.exists() && !dir.removeRecursively()) {
            return false;
        }
    }

    beginRemoveRows(QModelIndex(), row, end - 1);
    m_prefixes.erase(m_prefixes.begin() + row, m_prefixes.begin() + end);
    endRemoveRows();
    return true;
}

Prefix* SharedPrefixModel::prefixAtRow(int row)
{
    if (row >= 0 && std::cmp_less(row, m_prefixes.size())) {
        return &m_prefixes.at(row);
    }

    return nullptr;
}

bool SharedPrefixModel::isValidPrefixName(QStringView name)
{
    if (name.isEmpty()) {
        return false;
    }

    static const QRegularExpression nameRegex(QStringLiteral(R"(^(?!\.$)(?!\.\.$)[^\/\x00-\x1F\x7F]+$)")); // POSIX directory
    if (!nameRegex.matchView(name).hasMatch()) {
        return false;
    }

    return !containsName(name);
}

const std::vector<Prefix>& SharedPrefixModel::list() const
{
    return m_prefixes;
}