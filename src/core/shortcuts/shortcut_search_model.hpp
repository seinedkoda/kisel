#pragma once

#include <QAbstractListModel>

#include "core/shortcuts/shortcut_model.hpp"

namespace kisel {
class ShortcutSearchModel : public QAbstractListModel {
    Q_OBJECT

public:
    explicit ShortcutSearchModel(QObject* parent = nullptr);

    [[nodiscard]] int rowCount(const QModelIndex& parent = { }) const override;
    [[nodiscard]] QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;

    void setFilter(const QString& text);
    [[nodiscard]] QModelIndex sourceIndex(int row) const;
    static QString pathOf(const QModelIndex& index);

private:
    void collectMatches(const QModelIndex& parent, const QString& text);

    ShortcutModel* m_shortcutModel;
    QString m_filter;
    QList<QPersistentModelIndex> m_results;
};
}
