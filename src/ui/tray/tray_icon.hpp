#pragma once

#include <QMenu>
#include <QSystemTrayIcon>

#include "core/run/run_manager.hpp"

namespace kisel {
class TrayIcon : public QSystemTrayIcon {
    Q_OBJECT

public:
    explicit TrayIcon(RunManager* runManager);

private slots:
    void onProcessStarted(const QUuid& taskId, const QString& taskName, quint64 processId);
    void onProcessFinished(const QUuid& taskId);
    void onQuitTriggered();

private:
    QMenu m_menu;
    RunManager* m_runManager;
    QAction* m_separator;
    QHash<QUuid, QAction*> m_taskActionMap;
};
}