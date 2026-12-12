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
class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QPointer<RunItem> runItem);

private slots:
    void onExecutableChanged(const kisel::ExecutableFile& exeFile);
    void onPrefixChanged(const kisel::Prefix& prefix);
    void onCtChanged(const kisel::Ct& ct);
    void onRunTriggered();
    void onStopTriggered();
    void onProcessStarted(const QUuid& taskId, const QString& taskName, quint64 processId);
    void onProcessFinished(const QUuid& taskId);
    void onRunError(const QUuid& taskId, kisel::RunManager::RunError error, const QString& errorText);
    void onSelectExePathClicked();
    void onClearExePathTriggered();
    void onCreateShortcutClicked();
    void onPrefixTypeActivated(int index);
    void onPrefixActivated(int index);
    void onPrefixConfigureTriggered();
    void onPrefixComponentsTriggered();
    static void onPrefixListTriggered();
    void onCtActivated(int index);
    void onCtInstalled();
    static void onCtListClicked();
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
    QToolButton* m_selectExeButton;
    QComboBox* m_prefixTypeComboBox;
    QComboBox* m_prefixComboBox;
    QAction* m_prefixSettingsAction;
    QAction* m_prefixComponentsAction;
    QAction* m_prefixOpenAction;
    QToolButton* m_prefixMenuButton;
    QComboBox* m_ctComboBox;
    QToolButton* m_ctListButton;
};
};
