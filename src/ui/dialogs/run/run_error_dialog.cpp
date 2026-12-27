#include "run_error_dialog.hpp"

#include <QCoreApplication>

#include "ui/lists/proton_list_widget.hpp"

using namespace kisel;
void kisel::showRunErrorDialog(QWidget* parent, RunManager::RunError error, const QString& errorText)
{
    QMessageBox messageBox(parent);
    messageBox.setIcon(QMessageBox::Critical);
    const QString title = QCoreApplication::translate("runError", "Running error");
    messageBox.setWindowTitle(title);

    switch (error) {
    case RunManager::RunError::ProtonFileNotFound: {
        messageBox.setIcon(QMessageBox::Question);
        messageBox.setText(QCoreApplication::translate("runError", "The main \"proton\" file was not found, open the window for managing compatibility tools?"));
        messageBox.setDetailedText(errorText);
        messageBox.setStandardButtons(QMessageBox::Yes | QMessageBox::No);

        auto answer = messageBox.exec();
        if (answer == QMessageBox::Yes) {
            auto* protonListWidget = new ProtonListWidget();
            protonListWidget->resize(400, protonListWidget->height());
            protonListWidget->show();
        }
        return;
    }
    case RunManager::RunError::InvalidExecutable:
        messageBox.setText(QCoreApplication::translate("runError", "The executable file is not valid"));
        break;
    case RunManager::RunError::PrefixWriteError:
        messageBox.setText(QCoreApplication::translate("runError", "Failed to write prefix"));
        break;
    case RunManager::RunError::UmuNotFound:
        messageBox.setText(QCoreApplication::translate("runError", "\"umu-run\" not found"));
        break;
    case RunManager::RunError::WineNotFound:
        messageBox.setText(QCoreApplication::translate("runError", "\"wine\" not found"));
        break;
    case RunManager::RunError::WinetricksNotFound:
        messageBox.setText(QCoreApplication::translate("runError", "\"winetricks\" not found. Please install this package and try again"));
        break;
    case RunManager::RunError::FailedToStart:
        messageBox.setText(QCoreApplication::translate("runError", "Failed to start process"));
        break;
    case RunManager::RunError::Crashed:
        messageBox.setText(QCoreApplication::translate("runError", "Process error"));
        break;
    case RunManager::RunError::Timedout:
        messageBox.setText(QCoreApplication::translate("runError", "Process timeout"));
        break;
    case RunManager::RunError::ReadError:
        messageBox.setText(QCoreApplication::translate("runError", "Process read error"));
        break;
    case RunManager::RunError::WriteError:
        messageBox.setText(QCoreApplication::translate("runError", "Process write error"));
        break;
    default:
        messageBox.setText(QCoreApplication::translate("runError", "Unknown error"));
        break;
    }

    if (!errorText.isEmpty()) {
        messageBox.setDetailedText(errorText);
    }
    messageBox.setStandardButtons(QMessageBox::Ok);
    messageBox.exec();
}