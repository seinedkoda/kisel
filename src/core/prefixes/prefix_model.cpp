#include "prefix_model.hpp"

#include <QRegularExpression>

#include "core/settings/app_settings.hpp"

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
        createFromName(dirName);
    }

    if (m_prefixes.empty()) {
        createFromName(APP_SETTINGS->getDefaultSharedPrefixName());
    }

    endResetModel();
}

bool SharedPrefixModel::containsName(QStringView name)
{
    return std::ranges::any_of(m_prefixes, [&name](const QString& prefixName) { return prefixName == name; }, &Prefix::name);
}

Prefix& SharedPrefixModel::createFromName(const QString& prefixName)
{
    Prefix prefix(prefixPath(prefixName));

    int insertPos = rowCount();
    beginInsertRows(QModelIndex(), insertPos, insertPos);
    auto prefixIt = m_prefixes.insert(m_prefixes.begin() + insertPos, std::move(prefix));
    endInsertRows();
    return *prefixIt;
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
    if (!index.isValid() || row >= m_prefixes.size()) {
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
    if (row < 0 || row >= m_prefixes.size()) {
        return false;
    }

    Prefix& prefix = m_prefixes.at(row);
    if (prefix.isValid() && !prefix.dir().removeRecursively()) {
        return false;
    }

    beginRemoveRows(QModelIndex(), row, row);
    m_prefixes.erase(m_prefixes.begin() + row);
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