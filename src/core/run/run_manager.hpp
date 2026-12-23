#pragma once

#include <QProcess>
#include <QUuid>

#include "core/compatibilitytools/proton_model.hpp"
#include "core/prefixes/prefix_model.hpp"
#include "run_item.hpp"

namespace kisel {

class RunManager : public QObject {
    Q_OBJECT

public:
    enum RunError {
        InvalidExecutable,
        PrefixWriteError,
        ProtonFileNotFound,
        WineNotFound,
        UmuNotFound,
        WinetricksNotFound,
        FailedToStart,
        Crashed,
        Timedout,
        ReadError,
        WriteError,
        UnknownError,
    };

    explicit RunManager(SharedPrefixModel* prefixModel, ProtonModel* protonModel, QObject* parent = nullptr);

    QUuid startExe(const RunItem& runItem);
    QUuid startWineCfg(const QString& prefixPath);
    QUuid startExplorer(const QString& prefixPath);
    QUuid startRegedit(const QString& prefixPath);
    QUuid startUninstaller(const QString& prefixPath);
    QUuid startComponentsList(const QString& prefixPath, const QString& category);
    QUuid startInstalledComponentsList(const QString& prefixPath, const QString& category);
    QUuid startComponentsInstallation(const QString& prefixPath, const QStringList& components);
    bool isRunning(const QUuid& taskId);
    void stopAll();
    void stop(const QUuid& taskId);
    void kill(const QUuid& taskId);

signals:
    void processStarted(const QUuid& taskId, const QString& taskName, quint64 processId);
    void processFinished(const QUuid& taskId);
    void runError(const QUuid& taskId, kisel::RunManager::RunError error, const QString& errorText = "");
    void winetricksProcessFinished(const QUuid& taskId, int exitCode, QProcess::ExitStatus exitStatus, const QString& output);

private:
    void showError(const QUuid& taskId, kisel::RunManager::RunError error, const QString& errorText = "");
    bool setupPrefix(const QUuid& taskId, const Prefix& prefix);
    QStringList buildUmuCommand(
        const QUuid& taskId,
        QProcessEnvironment& env,
        const ExecutableFile& exeFile,
        const Prefix& prefix,
        PrefixSettings* prefixSettings,
        const Proton& proton);
    QStringList buildSteamProtonCommand(
        const QUuid& taskId,
        QProcessEnvironment& env,
        const ExecutableFile& exeFile,
        const Prefix& prefix,
        PrefixSettings* prefixSettings,
        const Proton& proton);
    QStringList buildWineCommand(
        const QUuid& taskId,
        const ExecutableFile& exeFile,
        PrefixSettings* prefixSettings);
    bool setupProton(const QUuid& taskId, const Proton& proton, PrefixSettings* prefixSettings);
    static QProcessEnvironment buildCommonEnv(const Prefix& prefix, const PrefixSettings* prefixSettings);
    static void setupUmuEnv(
        QProcessEnvironment& env,
        const PrefixSettings* prefixSettings,
        const Proton& proton,
        const QString& gameId);
    static void setupProtonEnv(
        QProcessEnvironment& env,
        const ExecutableFile& exeFile,
        const Prefix& prefix,
        const PrefixSettings* prefixSettings);
    static QStringList buildFlatpakSpawnCommand(const QProcessEnvironment& env);
    static QStringList finalizeRunCommand(const QStringList& runnerCommandParts, const PrefixSettings* prefixSettings);
    QProcess* makeProcess(
        const QUuid& taskId,
        const QString& taskName,
        QStringList commandParts,
        const QString& workingDirPath,
        QProcessEnvironment& env);
    static void setupExeProcessLogging(QProcess* process, const RunItem& runItem);
    QUuid startWinetricks(const QString& prefixPath, const QStringList& args, const QString& taskName = { });
    static RunError processErrorToRunError(QProcess::ProcessError error);

    QHash<QUuid, QProcess*> m_processMap;
    SharedPrefixModel* m_prefixModel;
    ProtonModel* m_protonModel;
};
}