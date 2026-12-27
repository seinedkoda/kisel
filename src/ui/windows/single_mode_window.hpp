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
    void onPrefixPlatformChanged(kisel::BaseSettings::Platform platform);
    void onProtonChanged(const kisel::Proton& proton);
    void onRunTriggered();
    void onStopTriggered();
    void onProcessStarted(const QUuid& taskId, const QString& taskName, quint64 processId);
    void onProcessFinished(const QUuid& taskId);
    void onRunError(const QUuid& taskId, kisel::RunManager::RunError error, const QString& errorText);
    void onBrowseExePath();
    void onClearExePathTriggered();
    void onCreateShortcutClicked();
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
    QToolButton* m_runStopButton;
    QToolButton* m_createShortcutButton;
    QToolButton* m_browseExePathButton;
    QComboBox* m_ctComboBox;
    QToolButton* m_ctListButton;
};
};
