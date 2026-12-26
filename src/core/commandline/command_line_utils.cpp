#include "command_line_utils.hpp"

#include <QApplication>
#include <QCommandLineParser>
#include <QMessageBox>
#include <QPointer>

#include "core/appsystem/app_system.hpp"

using namespace kisel;

QPointer<RunItem> kisel::parseCommandLine(const QStringList& args)
{
    QPointer<RunItem> runItem = new RunItem(qApp);

    QCommandLineParser parser;
    parser.setApplicationDescription(QCoreApplication::translate("cli", "Efficient launch of Windows programs"));
    parser.addHelpOption();
    parser.addVersionOption();

    QCommandLineOption prefixOption(
        { "p", "prefix" },
        QCoreApplication::translate("cli", "Run immediately in <PrefixName>"),
        "PrefixName", "");
    parser.addOption(prefixOption);

    parser.addPositionalArgument("file", QCoreApplication::translate("cli", "Path to the Windows executable file"));

    parser.process(args);

    if (parser.isSet(prefixOption)) {
        const QString prefixValue = parser.value(prefixOption).trimmed();
        const QDir prefixDir(prefixValue);
        if (!prefixValue.isEmpty() && PREFIX_MODEL->containsName(prefixValue)) { // By name
            runItem->setPrefixPath(PREFIX_MODEL->prefixPath(prefixValue));
            qInfo() << "Used the prefix name from the argument:" << prefixValue;
        } else if (!prefixValue.isEmpty() && prefixDir.exists()) { // By path
            const QString absolutePrefixPath = prefixDir.absolutePath();
            runItem->setPrefixPath(absolutePrefixPath);
            qInfo() << "Used the prefix path from the argument:" << absolutePrefixPath;
        } else {
            auto answer = QMessageBox::question(nullptr,
                QCoreApplication::translate("launch", "Warning"),
                QCoreApplication::translate("launch", "Prefix with name/path \"%1\" not found, use the default prefix?").arg(prefixValue));
            if (answer == QMessageBox::Yes) {
                qWarning() << "Prefix with name/path" << prefixValue << "not found, using default prefix";
                runItem->setPrefixByType(static_cast<AppSettings::PrefixType>(APP_SETTINGS->getDefaultPrefixType()));
            }
        }
    }

    const QStringList positionalArgs = parser.positionalArguments();
    if (!positionalArgs.isEmpty()) {
        runItem->setExecutablePath(positionalArgs.first());
    }

    return runItem;
}
