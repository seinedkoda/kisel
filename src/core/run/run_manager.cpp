#include "run_manager.hpp"

#include <QRegularExpression>
#include <QStandardPaths>
#include <QTimer>

#include "core/settings/app_settings.hpp"
#include "core/settings/base_settings.hpp"

using namespace Qt::StringLiterals;
using namespace kisel;

static const auto Y = "1"_L1;
static const auto N = "0"_L1;

RunManager::RunManager(SharedPrefixModel* prefixModel, ProtonModel* protonModel, QObject* parent)
    : QObject(parent)
    , m_prefixModel(prefixModel)
    , m_protonModel(protonModel)
{
}

QUuid RunManager::startExe(const RunItem& runItem)
{
    QUuid taskId = QUuid::createUuid();

    if (taskId.isNull()) {
        taskId = QUuid::createUuid();
    }

    const ExecutableFile& exeFile = runItem.exeFile();
    if (!exeFile.isValid()) {
        showError(taskId, InvalidExecutable, exeFile.path());
        return taskId;
    }

    const Prefix& prefix = runItem.prefix();
    PrefixSettings* prefixSettings = runItem.prefixSettings();
    if (!setupPrefix(taskId, prefix)) {
        return taskId;
    }

    QProcessEnvironment env = buildCommonEnv(prefix, prefixSettings);

    QStringList fullCommandParts;
    QStringList runnerCommandParts;

    switch (runItem.platformType()) {
    case BaseSettings::Platform::Steam:
        runnerCommandParts << buildSteamProtonCommand(taskId, env, exeFile, prefix, prefixSettings, runItem.proton());

        // Optionally disabling Proton isolation for Flatpak
        if (APP_SETTINGS->isFlatpak() && prefixSettings->getDisableProtonSandbox()) {
            fullCommandParts << buildFlatpakSpawnCommand(env);
        }
        break;
    case BaseSettings::Platform::Wine:
        runnerCommandParts << buildWineCommand(taskId, exeFile, prefixSettings);
        break;
    default:
        runnerCommandParts << buildUmuCommand(taskId, env, exeFile, prefix, prefixSettings, runItem.proton());
        break;
    }

    if (runnerCommandParts.isEmpty()) {
        return taskId;
    }

    fullCommandParts << finalizeRunCommand(runnerCommandParts, prefixSettings);

    const QString taskName = runItem.exeName();
    QProcess* process = makeProcess(taskId, taskName, fullCommandParts, runItem.workingDirPath(), env);

    if (APP_SETTINGS->getLoggingEnabled()) {
        setupExeProcessLogging(process, runItem);
    }

    process->start();
    return taskId;
}

void RunManager::showError(const QUuid& taskId, kisel::RunManager::RunError error, const QString& errorText)
{
    qCritical().nospace() << "Run error, code " << error << ". Error text: " << errorText;

    // Process asynchronously after receiving the taskId
    QTimer::singleShot(0, this, [this, taskId, error, errorText] {
        emit runError(taskId, error, errorText);
    });
}

bool RunManager::setupPrefix(const QUuid& taskId, const Prefix& prefix)
{
    if (!prefix.isValid()) {
        if (prefix.makeMinimalFiles()) {
            m_prefixModel->reload();
        } else {
            showError(taskId, PrefixWriteError, prefix.path());
            return false;
        }
    }

    return true;
}

QStringList RunManager::buildUmuCommand(
    const QUuid& taskId,
    QProcessEnvironment& env,
    const ExecutableFile& exeFile,
    const Prefix& prefix,
    PrefixSettings* prefixSettings,
    const Proton& proton)
{
    const QString umuPath = APP_SETTINGS->umuPath();
    if (umuPath.isEmpty()) {
        showError(taskId, UmuNotFound);
        return { };
    }

    if (!exeFile.isValid()) {
        showError(taskId, InvalidExecutable, exeFile.path());
        return { };
    }

    if (!setupProton(taskId, proton, prefixSettings)) {
        return { };
    }

    QString gameId = prefixSettings->getGameId();
    if (gameId.isEmpty()) {
        const QString steamAppId = exeFile.getSteamAppIdFromFile();
        if (steamAppId.isEmpty()) {
            gameId = QStringLiteral("umu-%1").arg(exeFile.cleanName());
        } else {
            gameId = QStringLiteral("umu-%1").arg(steamAppId);
        }
    }

    setupUmuEnv(env, prefixSettings, proton, gameId);

    QStringList commandParts { umuPath };

    if (exeFile.isMsi()) {
        commandParts << "msiexec"_L1 << "/i"_L1 << exeFile.path();
    } else if (exeFile.isCmd()) {
        commandParts << "cmd"_L1 << "/c"_L1 << exeFile.path();
    } else {
        commandParts << exeFile.path();
    }

    return commandParts;
}

QStringList RunManager::buildSteamProtonCommand(
    const QUuid& taskId,
    QProcessEnvironment& env,
    const ExecutableFile& exeFile,
    const Prefix& prefix,
    PrefixSettings* prefixSettings,
    const Proton& proton)
{
    if (!exeFile.isValid()) {
        showError(taskId, InvalidExecutable, exeFile.path());
        return { };
    }

    if (!setupProton(taskId, proton, prefixSettings)) {
        return { };
    }

    setupProtonEnv(env, exeFile, prefix, prefixSettings);

    QStringList commandParts { proton.runFilePath(), "run"_L1 };
    if (exeFile.isMsi()) {
        commandParts << "msiexec"_L1 << "/i"_L1 << exeFile.path();
    } else if (exeFile.isCmd()) {
        commandParts << "cmd"_L1 << "/c"_L1 << exeFile.path();
    } else {
        commandParts << exeFile.path();
    }

    return commandParts;
}

QStringList RunManager::buildWineCommand(
    const QUuid& taskId,
    const ExecutableFile& exeFile,
    PrefixSettings* prefixSettings)
{
    QString winePath;
    if (prefixSettings->getUseSystemWine()) {
        winePath = AppSettings::systemWinePath();
    } else {
        winePath = prefixSettings->getWinePath();
    }

    if (!QFileInfo::exists(winePath)) {
        showError(taskId, WineNotFound, winePath);
        return { };
    }

    if (!exeFile.isValid()) {
        showError(taskId, InvalidExecutable, exeFile.path());
        return { };
    }

    QStringList commandParts { winePath };

    if (exeFile.isMsi()) {
        commandParts << "msiexec"_L1 << "/i"_L1 << exeFile.path();
    } else if (exeFile.isCmd()) {
        commandParts << "cmd"_L1 << "/c"_L1 << exeFile.path();
    } else {
        commandParts << exeFile.path();
    }

    return commandParts;
}

bool RunManager::setupProton(const QUuid& taskId, const Proton& proton, PrefixSettings* prefixSettings)
{
    if (!proton.isValid()) {
        showError(taskId, ProtonFileNotFound, proton.dir().filePath("proton"_L1));
        return false;
    }

    const QString runProtonPath = proton.path();
    const QString prefixProtonPath = prefixSettings->getProtonPath();

    if (runProtonPath != prefixProtonPath) {
        prefixSettings->setProtonPath(runProtonPath); // Save run settings
    }

    return true;
}

QProcessEnvironment RunManager::buildCommonEnv(const Prefix& prefix, const PrefixSettings* prefixSettings)
{
    QProcessEnvironment env;

    // Load user variables from settings
    const QMap<QString, QVariant> map = prefixSettings->envMap();
    for (auto [key, value] : map.asKeyValueRange()) {
        env.insert(key, value.toString());
    }

    env.insert("WINEPREFIX"_L1, prefix.path());
    env.insert("MANGOHUD"_L1, prefixSettings->getMangoHudEnabled() ? Y : N);
    env.insert("OBS_VKCAPTURE"_L1, prefixSettings->getObsVkCaptureEnabled() ? Y : N);
    env.insert("PROTON_USE_XALIA"_L1, prefixSettings->getXaliaEnabled() ? Y : N);
    env.insert("PROTON_ENABLE_WAYLAND"_L1, prefixSettings->getWaylandEnabled() ? Y : N);
    env.insert("PROTON_USE_WOW64"_L1, prefixSettings->getWow64Enabled() ? Y : N);
    env.insert("PROTON_ENABLE_HDR"_L1, prefixSettings->getHdrEnabled() ? Y : N);
    env.insert("PROTON_USE_WINED3D"_L1, prefixSettings->getOpenGlEnabled() ? Y : N);
    env.insert("PROTON_ENABLE_NVAPI"_L1, prefixSettings->getNvapiEnabled() ? Y : N);
    env.insert("PROTON_USE_SDL"_L1, prefixSettings->getSdlInputEnabled() ? Y : N);

    return env;
}

void RunManager::setupUmuEnv(
    QProcessEnvironment& env,
    const PrefixSettings* prefixSettings,
    const Proton& proton,
    const QString& gameId)
{
    // ~/.local/share/umu or ~/.var/app/io.github.seinedkoda.kisel/data/umu/
    env.insert("UMU_FOLDERS_PATH", QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation));

    env.insert("GAMEID"_L1, gameId);
    env.insert("PROTONPATH"_L1, proton.path());
    env.insert("STORE"_L1, prefixSettings->getStore());
    env.insert("UMU_RUNTIME_UPDATE"_L1, APP_SETTINGS->getRuntimeAutoUpdate() ? Y : N);
    env.insert("UMU_USE_STEAM"_L1, prefixSettings->getSteamEnvEnabled() ? Y : N);
    env.insert("UMU_LOG"_L1, APP_SETTINGS->getLoggingEnabled() ? Y : N);
}

void RunManager::setupProtonEnv(
    QProcessEnvironment& env,
    const ExecutableFile& exeFile,
    const Prefix& prefix,
    const PrefixSettings* prefixSettings)
{
    // Set current language
    QString protonLocaleName = APP_SETTINGS->locale() % ".UTF-8"_L1;
    env.insert("HOST_LC_ALL"_L1, protonLocaleName);
    env.insert("LANG"_L1, protonLocaleName);

    // Set Steam system path
    const QDir& steamDir = APP_SETTINGS->steamDataDir();
    env.insert("STEAM_COMPAT_CLIENT_INSTALL_PATH"_L1, steamDir.absolutePath());
    env.insert("STEAM_COMPAT_DATA_PATH"_L1, prefix.path());

    if (prefixSettings->getSteamOverlayEnabled()) {
        const QString& steamOverlay32bit = steamDir.filePath("ubuntu12_32/gameoverlayrenderer.so"_L1);
        const QString& steamOverlay64bit = steamDir.filePath("ubuntu12_64/gameoverlayrenderer.so"_L1);
        env.insert("LD_PRELOAD"_L1, steamOverlay32bit % ":"_L1 % steamOverlay64bit);

        // The LD_PRELOAD does nothing if the vulkan layer is not enabled with this
        env.insert("ENABLE_VK_LAYER_VALVE_steam_overlay_1"_L1, "1"_L1);
    }

    // Steam overlay requires a non empty value on SteamGameId
    // If steam_appid.txt exists use it otherwise 480 (Spacewar)
    QString steamAppId = exeFile.getSteamAppIdFromFile();
    if (steamAppId.isEmpty()) {
        env.insert("SteamGameId"_L1, "480"_L1);
    } else {
        env.insert("SteamGameId"_L1, steamAppId);
    }

    if (prefixSettings->getOnlineFixEnabled()) {
        // Redefining DLLs for OnlineFix
        env.insert("WINEDLLOVERRIDES"_L1, "steam_api64=n;onlinefix64=n;winpixeventruntime=n,b"_L1);
    }
}

QStringList RunManager::buildFlatpakSpawnCommand(const QProcessEnvironment& env)
{
    QStringList flatpakSpawnCommandParts { "flatpak-spawn"_L1, "--host"_L1 };

    const QStringList& envKeys = env.keys();
    for (const QString& key : envKeys) {
        flatpakSpawnCommandParts << QStringLiteral("--env=%1=%2").arg(key, env.value(key));
    }

    return flatpakSpawnCommandParts;
}

QStringList RunManager::finalizeRunCommand(const QStringList& runnerCommandParts, const PrefixSettings* prefixSettings)
{
    QStringList finalCommandParts;
    QStringList baseCommandParts;

    // Optionally enabling Gamescope
    const QString& gamescopePath = APP_SETTINGS->gamescopePath();
    if (prefixSettings->getGamescopeEnabled() && !gamescopePath.isEmpty()) {
        baseCommandParts << gamescopePath << QProcess::splitCommand(prefixSettings->getGamescopeArgs()) << "--"_L1;
    }

    // %command%
    baseCommandParts << runnerCommandParts;

    // Adding a custom command parts from the settings
    QStringList customRunCommandParts = QProcess::splitCommand(prefixSettings->getCustomRunCommand());
    const qsizetype commandIdx = customRunCommandParts.indexOf("%command%"_L1);

    if (commandIdx >= 0) {
        QStringList leftCustomRunCommand = customRunCommandParts.mid(0, commandIdx);
        QStringList rightCustomRunCommand = customRunCommandParts.mid(commandIdx + 1);
        finalCommandParts << leftCustomRunCommand << baseCommandParts << rightCustomRunCommand;
    } else {
        finalCommandParts << baseCommandParts;
    }

    return finalCommandParts;
}

QProcess* RunManager::makeProcess(
    const QUuid& taskId,
    const QString& taskName,
    QStringList commandParts,
    const QString& workingDirPath,
    QProcessEnvironment& env)
{
    auto* process = new QProcess(this);

    const QString program = commandParts.takeFirst();
    process->setProgram(program);

    QProcessEnvironment fullEnv = QProcessEnvironment::systemEnvironment();
    fullEnv.insert(env);
    process->setProcessEnvironment(fullEnv);

    process->setWorkingDirectory(workingDirPath);
    process->setArguments(commandParts);

    m_processMap.insert(taskId, process);

    connect(process, &QProcess::started, this, [this, taskId, process, taskName] {
        quint64 processId = process->processId();
        qInfo().nospace() << "Start exe process (" << processId << "): " << taskName;
        emit processStarted(taskId, taskName, processId);
    });

    connect(process, &QProcess::errorOccurred, this, [this, taskId, process](QProcess::ProcessError procError) {
        RunError error = processErrorToRunError(procError);
        qCritical().nospace() << "Process (" << process->processId() << ") running error: " << error;
        showError(taskId, error, process->errorString());

        if (procError == QProcess::FailedToStart) {
            m_processMap.remove(taskId);
            process->deleteLater();
            emit processFinished(taskId);
        }
    });

    connect(process, &QProcess::finished, this, [this, taskId, process](int exitCode, QProcess::ExitStatus exitStatus) {
        qInfo().nospace() << "The process (" << process->processId() << ") terminated with the code: " << exitCode;
        m_processMap.remove(taskId);
        process->deleteLater();
        emit processFinished(taskId);
    });

    return process;
}

void RunManager::setupExeProcessLogging(QProcess* process, const RunItem& runItem)
{
    PrefixSettings* prefixSettings = runItem.prefixSettings();

    process->setProcessChannelMode(QProcess::MergedChannels);
    process->setStandardOutputFile(APP_SETTINGS->logFilePath(), QIODevice::Append);

    qDebug() << "=== KISEL-START-EXE-LOGGING ===" << QDateTime::currentDateTime().toString(Qt::ISODate) << "===";
    qDebug() << "EXECUTABLE:" << runItem.exePath();
    qDebug() << "PREFIX:" << runItem.prefixPath();
    switch (runItem.platformType()) {
    case BaseSettings::Platform::Steam:
        qDebug() << "PLATFORM: STEAM";
        qDebug() << "PROTON:" << runItem.protonPath();
        break;
    case BaseSettings::Platform::Wine: {
        QString winePath = prefixSettings->getUseSystemWine() ? AppSettings::systemWinePath() : prefixSettings->getWinePath();
        qDebug().nospace() << "PLATFORM: WINE(" << winePath << ")";
        break;
    }
    default:
        qDebug().nospace() << "PLATFORM: UMU(" << APP_SETTINGS->umuPath() << ")";
        qDebug() << "UMU RUNTIME AUTO-UPDATE:" << APP_SETTINGS->getRuntimeAutoUpdate();
        qDebug() << "PROTON:" << runItem.protonPath();
        break;
    }
    qDebug() << "SETTINGS:" << runItem.prefixSettings()->path();
    qDebug() << "COMMAND:" << process->program() % " " % process->arguments().join(u' ');
    qDebug() << "=== KISEL-ENVIRONMENT ===";

    // Hide sensitive user data from the log
    static const QRegularExpression sensitiveKeyPattern(
        R"((TOKEN|SECRET|PASSWORD|PASSWD|API_KEY|AUTH))"_L1,
        QRegularExpression::CaseInsensitiveOption);

    const QStringList envList = process->environment();
    for (const auto& e : envList) {
        const qsizetype equalPos = e.indexOf('='_L1);
        const QString key = equalPos >= 0 ? e.left(equalPos) : e;
        if (equalPos >= 0 && sensitiveKeyPattern.match(key).hasMatch()) {
            qDebug().noquote() << key % "=<DELETED>"_L1;
        } else {
            qDebug() << e;
        }
    }
    qDebug() << "===================\n";
}

QUuid RunManager::startWineCfg(const QString& prefixPath)
{
    return startWinetricks(prefixPath, { "winecfg"_L1 }, "Winetricks - winecfg"_L1);
}

QUuid RunManager::startExplorer(const QString& prefixPath)
{
    return startWinetricks(prefixPath, { "explorer"_L1 }, "Winetricks - explorer"_L1);
}

QUuid RunManager::startRegedit(const QString& prefixPath)
{
    return startWinetricks(prefixPath, { "regedit"_L1 }, "Winetricks - regedit"_L1);
}

QUuid RunManager::startUninstaller(const QString& prefixPath)
{
    return startWinetricks(prefixPath, { "uninstaller"_L1 }, "Winetricks - uninstaller"_L1);
}

QUuid RunManager::startComponentsList(const QString& prefixPath, const QString& category)
{
    return startWinetricks(prefixPath, { category, "list"_L1 }, tr("Updating the component list"));
}

QUuid RunManager::startInstalledComponentsList(const QString& prefixPath, const QString& category)
{
    return startWinetricks(prefixPath, { category, "list-installed"_L1 }, tr("Updating the list of installed components"));
}

QUuid RunManager::startComponentsInstallation(const QString& prefixPath, const QStringList& components)
{
    return startWinetricks(prefixPath, QStringList() << "-q"_L1 << components, tr("Installing components"));
}

QUuid RunManager::startWinetricks(const QString& prefixPath, const QStringList& args, const QString& taskName)
{
    const QUuid taskId = QUuid::createUuid();

    if (AppSettings::winetricksPath().isEmpty()) {
        showError(taskId, WinetricksNotFound);
        return taskId;
    }

    RunItem runItem;
    runItem.setPrefixPath(prefixPath);

    const Prefix& prefix = runItem.prefix();
    PrefixSettings* prefixSettings = runItem.prefixSettings();
    if (!setupPrefix(taskId, prefix)) {
        return taskId;
    }

    QProcessEnvironment env = buildCommonEnv(prefix, prefixSettings);

    QStringList runnerCommandParts;
    if (runItem.platformType() == PrefixSettings::Wine) {
        runnerCommandParts << AppSettings::winetricksPath();
    } else {
        const QString umuPath = APP_SETTINGS->umuPath();
        if (umuPath.isEmpty()) {
            showError(taskId, UmuNotFound);
            return taskId;
        }

        runItem.setPreferredProton();
        const Proton& proton = runItem.proton();
        if (!setupProton(taskId, proton, prefixSettings)) {
            return taskId;
        }

        setupUmuEnv(env, prefixSettings, proton, prefixSettings->getGameId());

        // Don't use pure winetricks!
        runnerCommandParts << umuPath << "winetricks"_L1 << args;
    }

    QStringList fullCommandParts = finalizeRunCommand(runnerCommandParts, prefixSettings);

    QProcess* process = makeProcess(taskId, taskName, fullCommandParts, runItem.workingDirPath(), env);

    connect(process, &QProcess::finished, this, [this, process, taskId](int exitCode, QProcess::ExitStatus exitStatus) {
        qInfo().nospace() << "The winetricks process (" << process->processId() << ") terminated with the code: " << exitCode;

        QString output = QString::fromUtf8(process->readAllStandardOutput());

        if (!output.isEmpty()) {
            qDebug().noquote().nospace() << "=== WINETRICKS OUTPUT ===\n"
                                         << output << "\n=== END OF OUTPUT ===";
        }

        m_processMap.remove(taskId);
        process->deleteLater();

        emit winetricksProcessFinished(taskId, exitCode, exitStatus, output);
    });

    connect(process, &QProcess::errorOccurred, this, [this, process, taskId](QProcess::ProcessError procError) {
        if (procError == QProcess::FailedToStart) {
            emit winetricksProcessFinished(taskId, -1, QProcess::CrashExit, process->errorString());
        }
    });

    qDebug() << "=== START WINETRICKS ===\nCOMMAND:" << fullCommandParts.join(' '_L1) << "\nPREFIX:" << prefixPath << "\n======";

    process->start();
    return taskId;
}

bool RunManager::isRunning(const QUuid& taskId)
{
    return m_processMap.contains(taskId);
}

void RunManager::stopAll()
{
    if (m_processMap.isEmpty()) {
        return;
    }

    qInfo() << "Stop all tasks:" << m_processMap.count();

    const auto processList = m_processMap.values();
    for (auto* process : processList) {
        if (process->state() == QProcess::NotRunning) {
            continue;
        }
        qInfo() << "Termination of the process:" << process->processId();
        process->terminate();
        QTimer::singleShot(3000, process, [process] {
            if (process->state() != QProcess::NotRunning) {
                qWarning() << "Killing the process after a long wait:" << process->processId();
                process->kill();
            }
        });
    }
}

void RunManager::stop(const QUuid& id)
{
    QProcess* process = m_processMap.value(id);
    if (process == nullptr || process->state() == QProcess::NotRunning) {
        return;
    }

    qInfo() << "Manual termination of the process:" << process->processId();
    process->terminate();
    QTimer::singleShot(3000, process, [process] {
        if (process->state() != QProcess::NotRunning) {
            qWarning() << "Killing the process after a long wait:" << process->processId();
            process->kill();
        }
    });
}

void RunManager::kill(const QUuid& id)
{
    QProcess* process = m_processMap.value(id);
    if (process == nullptr || process->state() == QProcess::NotRunning) {
        return;
    }

    qInfo() << "Manual killing of the process:" << process->processId();
    process->kill();
}

kisel::RunManager::RunError RunManager::processErrorToRunError(QProcess::ProcessError error)
{
    switch (error) {
    case QProcess::FailedToStart:
        return FailedToStart;
    case QProcess::Crashed:
        return Crashed;
    case QProcess::Timedout:
        return Timedout;
    case QProcess::ReadError:
        return ReadError;
    case QProcess::WriteError:
        return WriteError;
    default:
        return UnknownError;
    }
}
