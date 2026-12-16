#include "library_item_delegate.hpp"

#include <QApplication>
#include <QPainter>
#include <QTextLayout>

#include "core/settings/app_settings.hpp"

using namespace kisel;

LibraryItemDelegate::LibraryItemDelegate(QObject* parent)
    : QStyledItemDelegate(parent)
{
}

void LibraryItemDelegate::setViewOptions(QListView::ViewMode mode, int iconExtent)
{
    m_viewMode = mode;
    m_iconExtent = iconExtent;
}

int LibraryItemDelegate::iconExtent() const
{
    return m_iconExtent;
}

QSize LibraryItemDelegate::sizeHint(const QStyleOptionViewItem& option, const QModelIndex& index) const
{
    QStyleOptionViewItem opt = option;
    initStyleOption(&opt, index);

    const int textHeight = opt.fontMetrics.lineSpacing() * s_textMaxLines;

    if (m_viewMode == QListView::IconMode) {
        return { (m_iconExtent * 2) + s_textInlinePadding, s_iconTopPadding + m_iconExtent + s_gap + textHeight + s_iconTopPadding };
    }

    return { 0, qMax(m_iconExtent, textHeight) + (2 * s_iconTopPadding) };
}

void LibraryItemDelegate::paint(
    QPainter* painter,
    const QStyleOptionViewItem& option,
    const QModelIndex& index) const
{
    QStyleOptionViewItem opt = option;
    initStyleOption(&opt, index);

    const QString text = opt.text;
    QIcon icon = opt.icon;

    // Remove text and icon from the style
    opt.text.clear();
    opt.icon = QIcon();
    opt.features &= ~(QStyleOptionViewItem::HasDisplay | QStyleOptionViewItem::HasDecoration); // Disable display text/icon

    // Draw a background in application style
    QApplication::style()->drawPrimitive(QStyle::PE_PanelItemViewItem, &opt, painter, opt.widget);

    const QRect rect = opt.rect;
    const int lineSpace = opt.fontMetrics.lineSpacing();
    const int textHeight = lineSpace * s_textMaxLines;
    const bool isIconViewMode = (m_viewMode == QListView::IconMode);

    QRect iconRect;
    QRect textRect;
    Qt::Alignment horAlign;

    if (isIconViewMode) {
        iconRect = QRect(
            rect.x() + ((rect.width() - m_iconExtent) / 2),
            rect.y() + s_iconTopPadding,
            m_iconExtent, m_iconExtent);
        textRect = QRect(
            rect.x() + s_iconTopPadding,
            iconRect.bottom() + 1 + s_gap,
            rect.width() - (2 * s_iconTopPadding), textHeight);
        horAlign = Qt::AlignHCenter;
    } else {
        iconRect = QRect(
            rect.x() + s_iconTopPadding,
            rect.y() + ((rect.height() - m_iconExtent) / 2),
            m_iconExtent, m_iconExtent);
        const int textStart = iconRect.right() + 1 + (s_gap * 2);
        textRect = QRect(
            textStart,
            rect.y() + ((rect.height() - textHeight) / 2),
            rect.right() + 1 - textStart - s_iconTopPadding, textHeight);
        horAlign = Qt::AlignLeft;
    }

    // Draw icon
    if (icon.isNull()) {
        icon = AppSettings::defaultPixIcon();
    }
    const QIcon::Mode iconMode = opt.state.testFlag(QStyle::State_Selected) ? QIcon::Selected : QIcon::Normal;
    paintIcon(painter, icon, iconRect, iconMode);

    // Draw text
    const QPalette::ColorGroup colorGroup = opt.state.testFlag(QStyle::State_Active) ? QPalette::Active : QPalette::Inactive;
    painter->save();
    painter->setPen(opt.palette.color(colorGroup, opt.state.testFlag(QStyle::State_Selected) ? QPalette::HighlightedText : QPalette::Text));

    // ListMode text is VCenterAlign / IconMode text is TopAlign
    const QStringList lines = wrapText(text, opt.font, textRect.width());
    int y = textRect.y();
    if (!isIconViewMode) {
        y += static_cast<int>((textHeight - (lines.size() * lineSpace)) / 2);
    }

    for (const QString& line : lines) {
        painter->drawText(
            QRect(textRect.x(), y, textRect.width(), lineSpace),
            static_cast<int>(horAlign | Qt::AlignVCenter | Qt::TextSingleLine),
            line);
        y += lineSpace;
    }

    painter->restore();
}

void LibraryItemDelegate::paintIcon(
    QPainter* painter, const QIcon& icon, const QRect& rect,
    QIcon::Mode mode, QIcon::State state) const
{
    if (icon.isNull()) {
        return;
    }

    QSize iconSize = icon.actualSize(QSize(m_iconExtent, m_iconExtent));

    if (iconSize.isEmpty()
        || (iconSize.width() >= rect.width() && iconSize.height() >= rect.height())) {
        icon.paint(painter, rect, Qt::AlignCenter, mode, state);
        return;
    }

    // Icon scale
    const QPixmap pixmap = icon.pixmap(iconSize, mode, state);
    const QSize targetSize = pixmap.deviceIndependentSize().toSize().scaled(rect.size(), Qt::KeepAspectRatio);
    const QRect destRect(
        rect.x() + ((rect.width() - targetSize.width()) / 2),
        rect.y() + ((rect.height() - targetSize.height()) / 2),
        targetSize.width(), targetSize.height());

    painter->save();
    painter->setRenderHint(QPainter::SmoothPixmapTransform);
    painter->drawPixmap(destRect, pixmap);
    painter->restore();
}

QStringList LibraryItemDelegate::wrapText(const QString& text, const QFont& font, int width)
{
    QStringList lines;
    if (text.isEmpty() || width <= 0) {
        return lines;
    }

    QTextLayout layout(text, font);
    QTextOption opt;
    opt.setWrapMode(QTextOption::WrapAtWordBoundaryOrAnywhere);
    layout.setTextOption(opt);

    layout.beginLayout();
    while (true) {
        QTextLine line = layout.createLine();
        if (!line.isValid()) {
            break;
        }
        line.setLineWidth(width);

        const int start = line.textStart();
        if (lines.size() == s_textMaxLines - 1) {
            lines << QFontMetrics(font).elidedText(text.mid(start), Qt::ElideRight, width);
            break;
        }
        lines << text.mid(start, line.textLength()).trimmed();
    }
    layout.endLayout();

    return lines;
}
