#pragma once

#include <QComboBox>
#include <QToolButton>

#include "core/run/run_item.hpp"
#include "ui/primitives/line.hpp"

namespace kisel {
class PrefixWidget : public QWidget {
    Q_OBJECT

public:
    explicit PrefixWidget(RunItem* runItem, QWidget* parent = nullptr);

signals:
    void prefixPlatformChanged(kisel::PrefixSettings::Platform platform);

private slots:
    void onPrefixChanged(const kisel::Prefix& prefix);
    void onCreatePrefixClicked();
    void onPrefixSettingsClicked();
    void onPrefixRenameTriggered();
    void onPrefixComponentsTriggered();
    void onPrefixListTriggered();
    void onBrowsePrefixPath();

private:
    RunItem* m_runItem;
    PrefixSettings::Platform m_prefixPlatform;
    QComboBox* m_prefixTypeComboBox;
    QToolButton* m_createPrefixButton;
    Line* m_createPrefixSeparator;
    QToolButton* m_prefixSettingsButton;
    QComboBox* m_prefixComboBox;
    QLineEdit* m_customPrefixPathEdit;
    QToolButton* m_browsePrefixPathButton;
    QAction* m_prefixRenameAction;
    QMenu* m_prefixToolsMenu;
    QAction* m_prefixOpenAction;
};
}