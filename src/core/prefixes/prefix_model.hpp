#pragma once

#include <QAbstractListModel>

#include "prefix.hpp"

namespace kisel {
class SharedPrefixModel : public QAbstractListModel {
    Q_OBJECT

public:
    explicit SharedPrefixModel(QObject* parent = nullptr);
    [[nodiscard]] int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    [[nodiscard]] Qt::ItemFlags flags(const QModelIndex& index) const override;
    [[nodiscard]] QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    bool removeRows(int row, int count, const QModelIndex& parent = QModelIndex()) override;

    void reload();
    bool containsName(QStringView name);
    Prefix* createFromName(const QString& prefixName);
    QString renamePrefix(const QModelIndex& index, const QString& newName);
    [[nodiscard]] QModelIndex indexOf(const Prefix& prefix) const;
    [[nodiscard]] QString pathAtRow(int row) const;
    [[nodiscard]] QString prefixPath(const QString& name) const;
    [[nodiscard]] QString defaultPrefixPath() const;
    [[nodiscard]] Prefix* prefixAtRow(int row);
    [[nodiscard]] const std::vector<Prefix>& list() const;
    bool isValidPrefixName(QStringView name);

private:
    void addFromName(const QString& prefixName);

    std::vector<Prefix> m_prefixes;
    QDir m_prefixesDir;
};
}
