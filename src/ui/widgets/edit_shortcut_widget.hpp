#pragma once

#include <QComboBox>
#include <QLineEdit>
#include <QWidget>

#include "core/run/run_item.hpp"
#include "core/shortcuts/shortcut.hpp"

namespace kisel {
class EditShortcutWidget : public QWidget {
    Q_OBJECT

public:
    explicit EditShortcutWidget(Shortcut* shortcut, QWidget* parent = nullptr);

    void apply();

private slots:
    void onPrefixChanged(const kisel::Prefix& prefix);
    void onExeIconSizeTriggered(QAction* action);
    void onCustomIconTriggered();
    void onDefaultIconTriggered();

private:
    void setupUi();
    void updateIconSizes(const QIcon& icon);
    static const QMap<QString, QString>& categoryMap();

    QActionGroup* m_exeIconActionGroup;
    QString m_customIconPath;
    const QSize m_fixedIconSize;
    RunItem* m_runItem;
    Shortcut* m_shortcut;
    QLineEdit* m_nameLineEdit;
    QToolButton* m_iconToolButton;
    QList<QSize> m_iconSizes;
    QSize m_currentIconSize;
    QMenu* m_iconMenu;
    QComboBox* m_categoryComboBox;
    QComboBox* m_prefixTypeComboBox;
    QComboBox* m_prefixComboBox;
};
}