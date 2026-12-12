#pragma once

#include <QListView>
#include <QStyledItemDelegate>
#include <QTableView>

namespace kisel {
class CtListWidget : public QWidget {
    Q_OBJECT

public:
    explicit CtListWidget(QWidget* parent = nullptr);

private slots:
    void openAddNewCtDialog();
    void onInstallationError(const QString& errorText);
    void onInstalledListContextMenuRequested(const QPoint& pos);
    void onInstallationProcessContextMenuRequested(const QPoint& pos);

private:
    QListView* m_ctListView;
    QTableView* m_ctInstallTableView;
};

class ProgressBarDelegate : public QStyledItemDelegate {
    Q_OBJECT

public:
    using QStyledItemDelegate::QStyledItemDelegate;

    void paint(QPainter* painter, const QStyleOptionViewItem& option, const QModelIndex& index) const override;
};
}