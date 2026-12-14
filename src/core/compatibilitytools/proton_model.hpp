#pragma once

#include <QAbstractListModel>

#include "proton.hpp"

namespace kisel {
class ProtonModel : public QAbstractListModel {
    Q_OBJECT

public:
    enum Columns {
        NameColumn = 0,
        StatusColumn = 1,
    };

    explicit ProtonModel(QObject* parent = nullptr);
    [[nodiscard]] int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    [[nodiscard]] Qt::ItemFlags flags(const QModelIndex& index) const override;
    [[nodiscard]] QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;

    void removeIndexes(const QModelIndexList& indexes);
    [[nodiscard]] const Proton* protonAtRow(int row) const;
    [[nodiscard]] QString pathAtRow(int row) const;
    [[nodiscard]] int indexOfPath(QStringView protonPath) const;
    QModelIndex add(std::unique_ptr<Proton> proton);
    Proton* createFromPath(const QString& path);
    [[nodiscard]] QString defaultProtonPath() const;

private:
    void reload();

    std::vector<Proton> m_protons;
};
}
