#pragma once

#include <QAbstractListModel>

#include "ct.hpp"

namespace kisel {
class CtModel : public QAbstractListModel {
    Q_OBJECT

public:
    enum Columns {
        NameColumn = 0,
        StatusColumn = 1,
    };

    explicit CtModel(QObject* parent = nullptr);
    [[nodiscard]] int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    [[nodiscard]] Qt::ItemFlags flags(const QModelIndex& index) const override;
    [[nodiscard]] QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;

    void removeIndexes(const QModelIndexList& indexes);
    [[nodiscard]] const Ct* ctAtRow(int row) const;
    [[nodiscard]] QString pathAtRow(int row) const;
    [[nodiscard]] int indexOfPath(QStringView ctPath) const;
    QModelIndex add(std::unique_ptr<Ct> ct);
    Ct* createFromPath(const QString& path);
    [[nodiscard]] QString defaultCtPath() const;

private:
    void reload();

    std::vector<Ct> m_cts;
};
}
