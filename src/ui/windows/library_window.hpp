#pragma once

#include <QListView>
#include <QMainWindow>
#include <QPointer>
#include <QStackedWidget>
#include <QToolButton>
#include <QUrl>
#include <optional>

#include "core/run/run_manager.hpp"
#include "core/shortcuts/shortcut_search_model.hpp"
#include "ui/widgets/library_item_delegate.hpp"

namespace kisel {
class LibraryWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit LibraryWindow(QPointer<RunItem> runItem);

private slots:
    void onCreateShortcut();
    void onCreateFolder();
    void onOpenCurrentLocation();
    void onRefresh();
    void onBack();
    void onForward();
    void onUp();
    void onHome();
    void onSearchResultActivated(const QModelIndex& proxyIndex);
    void onCurrentChanged(const QModelIndex& current, const QModelIndex& previous);
    void onContextMenuRequested(const QPoint& pos);
    void onBrowseExePath();
    void onExecutableChanged(const kisel::ExecutableFile& exeFile);
    void onRun();
    void onStop();
    void onProcessStarted(const QUuid& taskId, const QString& taskName, quint64 processId);
    void onProcessFinished(const QUuid& taskId);
    void onRunError(const QUuid& taskId, kisel::RunManager::RunError error, const QString& errorText);
    void onSingleModeTriggered();

private:
    struct HistoryEntry {
        bool isRoot = false;
        QString path;
        bool operator==(const HistoryEntry&) const = default;
    };

    void navigateTo(const QModelIndex& index, bool addToHistory = true);
    void updateNavActions();
    void applyViewOptions(QListView::ViewMode mode, int iconExtent);
    [[nodiscard]] QModelIndex indexForPath(const QString& path) const;
    [[nodiscard]] std::optional<QModelIndex> resolveHistoryEntry(const HistoryEntry& entry) const;

    QPointer<RunItem> m_runItem;
    QUuid m_taskId;
    QString m_taskName;
    QList<HistoryEntry> m_history;
    int m_historyPos = -1;
    ShortcutSearchModel* m_searchModel;
    QString m_lastExeSearchPath;
    QToolButton* m_goBackButton;
    QToolButton* m_goForwardButton;
    QToolButton* m_goUpButton;
    QToolButton* m_goHomeButton;
    QAction* m_backAction;
    QAction* m_forwardAction;
    QAction* m_upAction;
    QAction* m_homeAction;
    QToolButton* m_currentLocationButton;
    QAction* m_createShortcutAction;
    QAction* m_createFolderAction;
    QAction* m_openCurrentLocationAction;
    QAction* m_refreshAction;
    QUrl m_currentPath;
    QLineEdit* m_searchLineEdit;
    QStackedWidget* m_viewStack;
    QListView* m_searchView;
    QListView* m_listView;
    QToolButton* m_runStopButton;
    QAction* m_runAction;
    QAction* m_stopAction;
    QAction* m_clearExeAction;
    QToolButton* m_browseExePathButton;
    LibraryItemDelegate* m_itemDelegate;
    QAction* m_viewModeAction;
};
}