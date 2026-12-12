#include "command_line_utils.hpp"

#include <QApplication>
#include <QCommandLineParser>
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
        const QString prefixValue = parser.value(prefixOption);
        const QDir prefixDir(prefixValue);
        if (prefixDir.isAbsolute() || prefixDir.isRelative()) { // By path
            const QString absolutePrefixPath = prefixDir.absolutePath();
            runItem->setPrefixPath(absolutePrefixPath);
            qInfo() << "Used the prefix path from the argument:" << absolutePrefixPath;
        } else { // By name
            const QString sharedPrefixPath = PREFIX_MODEL->prefixPath(prefixValue);
            if (QFileInfo::exists(sharedPrefixPath)) {
                qWarning() << "Prefix with name" << prefixValue << "not found, using default prefix";
                runItem->setPrefixPath(PREFIX_MODEL->defaultPrefixPath());
            } else {
                runItem->setPrefixPath(sharedPrefixPath);
                qInfo() << "Used the prefix name from the argument:" << prefixValue;
            }
        }
    }

    const QStringList positionalArgs = parser.positionalArguments();
    if (!positionalArgs.isEmpty()) {
        runItem->setExecutablePath(positionalArgs.first());
    }

    return runItem;
}
