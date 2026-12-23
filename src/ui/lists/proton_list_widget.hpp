#pragma once

#include <QListView>
#include <QStyledItemDelegate>
#include <QTableView>

namespace kisel {
class ProtonListWidget : public QWidget {
    Q_OBJECT

public:
    explicit ProtonListWidget(QWidget* parent = nullptr);

private slots:
    void openAddNewProtonDialog();
    void onInstallationError(const QString& errorText);
    void onInstalledListContextMenuRequested(const QPoint& pos);
    void onInstallationProcessContextMenuRequested(const QPoint& pos);

private:
    QListView* m_protonListView;
    QTableView* m_protonInstallTableView;
};

class ProgressBarDelegate : public QStyledItemDelegate {
    Q_OBJECT

public:
    using QStyledItemDelegate::QStyledItemDelegate;

    void paint(QPainter* painter, const QStyleOptionViewItem& option, const QModelIndex& index) const override;
};
}