#include <QApplication>

#include "core/appsystem/app_system.hpp"
#include "core/commandline/command_line_utils.hpp"
#include "core/logging/logging.hpp"
#include "core/run/run_item.hpp"
#include "core/settings/app_settings.hpp"
#include "ui/dialogs/run/run_error_dialog.hpp"
#include "ui/tray/tray_icon.hpp"
#include "ui/windows/library_window.hpp"
#include "ui/windows/single_mode_window.hpp"

void instantRun(const kisel::RunItem& runItem)
{
    auto taskId = kisel::RUN_MANAGER->startExe(runItem);
    QObject::connect(kisel::RUN_MANAGER, &kisel::RunManager::runError, qApp,
        [](const QUuid& taskId, kisel::RunManager::RunError error, const QString& errorText) {
            kisel::showRunErrorDialog(nullptr, error, errorText);
            QApplication::exit(1);
        });
}

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    QApplication::setApplicationName("kisel");
    QApplication::setApplicationVersion(APP_VERSION);
    QApplication::setDesktopFileName(APP_DESKTOP_NAME);

    kisel::APP_SETTINGS->createAppDirectories();

    if (kisel::APP_SETTINGS->getLoggingEnabled()) {
        kisel::setupLogging();
    }

    kisel::APP_SETTINGS->installLocale();
    kisel::APP_SETTINGS->applyCurrentStyle();

    QApplication::setApplicationDisplayName(QCoreApplication::translate("main", "Kisel"));
    QApplication::setWindowIcon(kisel::AppSettings::defaultPixIcon());

    QPointer<kisel::RunItem> runItem = kisel::parseCommandLine(QApplication::arguments());

    kisel::TrayIcon trayIcon(kisel::RUN_MANAGER);

    bool exeIsValid = runItem->exeIsValid();
    if (exeIsValid && runItem->prefixIsValid()) {
        runItem->setPreferredProton();
        instantRun(*runItem);
    } else if (exeIsValid && kisel::APP_SETTINGS->getInstantRunEnabled()) {
        runItem->setPreferredPrefix();
        runItem->setPreferredProton();
        instantRun(*runItem);
    } else if (kisel::APP_SETTINGS->getLibraryModeEnabled() && !exeIsValid) {
        auto* libraryWindow = new kisel::LibraryWindow(runItem);
        libraryWindow->show();
    } else {
        auto* mainWindow = new kisel::SingleModeWindow(runItem);
        mainWindow->show();
    }

    return QApplication::exec();
}
