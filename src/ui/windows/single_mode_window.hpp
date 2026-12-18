#pragma once

#include <QCheckBox>
#include <QComboBox>
#include <QLabel>
#include <QMainWindow>
#include <QPointer>
#include <QPushButton>
#include <QToolButton>
#include <QUuid>

#include "core/run/run_manager.hpp"

namespace kisel {
class SingleModeWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit SingleModeWindow(QPointer<RunItem> runItem);

private slots:
    void onExecutableChanged(const kisel::ExecutableFile& exeFile);
    void onPrefixChanged(const kisel::Prefix& prefix);
    void onPrefixPlatformChanged();
    void onProtonChanged(const kisel::Proton& proton);
    void onRunTriggered();
    void onStopTriggered();
    void onProcessStarted(const QUuid& taskId, const QString& taskName, quint64 processId);
    void onProcessFinished(const QUuid& taskId);
    void onRunError(const QUuid& taskId, kisel::RunManager::RunError error, const QString& errorText);
    void onBrowseExePath();
    void onClearExePathTriggered();
    void onCreateShortcutClicked();
    void onPrefixTypeActivated(int index);
    void onPrefixActivated(int index);
    void onPrefixConfigureTriggered();
    void onPrefixComponentsTriggered();
    static void onPrefixListTriggered();
    void onProtonActivated(int index);
    void onProtonInstalled();
    static void onProtonListClicked();
    void onLibraryModeTriggered();
    void onAppSettingsClicked();
    void onAboutAppClicked();

private:
    const QSize m_exeIconSize;
    const QPixmap m_unknownExePixmap;
    QString m_lastExeSearchPath;
    QPointer<RunItem> m_runItem;
    QUuid m_taskId;
    QLabel* m_exeIconLabel;
    QLabel* m_exeNameLabel;
    QAction* m_runAction;
    QAction* m_stopAction;
    QMenu* m_prefixToolsMenu;
    QToolButton* m_runStopButton;
    QToolButton* m_createShortcutButton;
    QToolButton* m_browseExePathButton;
    QComboBox* m_prefixTypeComboBox;
    QComboBox* m_prefixComboBox;
    QToolButton* m_prefixSettingsButton;
    QAction* m_prefixSettingsAction;
    QAction* m_prefixComponentsAction;
    QAction* m_prefixOpenAction;
    QToolButton* m_prefixMenuButton;
    QComboBox* m_ctComboBox;
    QToolButton* m_ctListButton;
};
};
