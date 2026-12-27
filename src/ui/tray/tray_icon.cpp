#include "tray_icon.hpp"

#include <QAction>
#include <QCoreApplication>
#include <QMenu>

using namespace kisel;

TrayIcon::TrayIcon(RunManager* runManager)
    : QSystemTrayIcon(AppSettings::defaultThemeIcon(), runManager)
    , m_runManager(runManager)
    , m_separator(m_menu.addSeparator())
{
    auto* quitAction = m_menu.addAction(QIcon::fromTheme("application-exit"), tr("Exit"));
    connect(quitAction, &QAction::triggered, this, &TrayIcon::onQuitTriggered);

    connect(runManager, &RunManager::processStarted, this, &TrayIcon::onProcessStarted);
    connect(runManager, &RunManager::processFinished, this, &TrayIcon::onProcessFinished);

    setContextMenu(&m_menu);
}

void TrayIcon::onProcessStarted(const QUuid& taskId, const QString& taskName, quint64 processId)
{
    auto* taskMenu = m_menu.addMenu(QStringLiteral("%1 (%2)").arg(taskName).arg(processId));
    m_menu.insertMenu(m_separator, taskMenu);

    auto* stopAction = taskMenu->addAction(QIcon::fromTheme("media-playback-stop"), tr("Terminate"));
    connect(stopAction, &QAction::triggered, m_runManager, [this, taskId] { m_runManager->stop(taskId); });

    auto* killAction = taskMenu->addAction(QIcon::fromTheme("window-close"), tr("KILL"));
    connect(killAction, &QAction::triggered, m_runManager, [this, taskId] { m_runManager->kill(taskId); });

    m_taskActionMap.insert(taskId, taskMenu->menuAction());

    const qsizetype taskCount = m_taskActionMap.count();
    if (taskCount == 1) {
        setToolTip(tr("Kisel: %1").arg(taskName));
    } else {
        setToolTip(tr("Kisel: %1 tasks").arg(taskCount));
    }

    show();
}

void TrayIcon::onProcessFinished(const QUuid& taskId)
{
    if (m_taskActionMap.contains(taskId)) {
        QAction* taskAction = m_taskActionMap.take(taskId);
        m_menu.removeAction(taskAction);
        if (QMenu* taskMenu = taskAction->menu()) {
            taskMenu->deleteLater();
        }
        taskAction->deleteLater();
    }

    const qsizetype taskCount = m_taskActionMap.count();
    if (taskCount == 1) {
        auto firstItem = m_taskActionMap.constBegin();
        setToolTip(tr("Kisel: %1").arg(firstItem.value()->text()));
    } else {
        setToolTip(tr("Kisel: %1 tasks").arg(taskCount));
    }

    setVisible(taskCount > 0);
}

void TrayIcon::onQuitTriggered()
{
    m_runManager->stopAll();
    qApp->quit();
}