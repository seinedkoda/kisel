#pragma once

#include <QListView>
#include <QStyledItemDelegate>

namespace kisel {
class LibraryItemDelegate : public QStyledItemDelegate {
    Q_OBJECT

public:
    explicit LibraryItemDelegate(QObject* parent = nullptr);

    void paint(
        QPainter* painter,
        const QStyleOptionViewItem& option,
        const QModelIndex& index) const override;
    [[nodiscard]] QSize sizeHint(
        const QStyleOptionViewItem& option,
        const QModelIndex& index) const override;
    void paintIcon(
        QPainter* p,
        const QIcon& icon,
        const QRect& rect,
        QIcon::Mode mode,
        QIcon::State state = QIcon::Off) const;
    void setViewOptions(QListView::ViewMode mode, int iconExtent);
    [[nodiscard]] int iconExtent() const;

private:
    static QStringList wrapText(const QString& text, const QFont& font, int width);

    static constexpr int s_textMaxLines = 2;
    static constexpr int s_iconTopPadding = 6;
    static constexpr int s_textInlinePadding = 24;
    static constexpr int s_gap = 4;
    QListView::ViewMode m_viewMode = QListView::ListMode;
    int m_iconExtent = 32;
};
}