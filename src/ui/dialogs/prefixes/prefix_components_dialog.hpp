#pragma once

#include <QComboBox>
#include <QDialog>
#include <QLineEdit>
#include <QListWidget>
#include <QObject>
#include <QProcess>
#include <QProgressBar>
#include <QPushButton>
#include <QUuid>

#include "core/prefixes/prefix.hpp"

namespace kisel {
class PrefixComponentsDialog : public QDialog {
    Q_OBJECT

public:
    explicit PrefixComponentsDialog(const QString& prefixPath, QWidget* parent = nullptr);

protected:
    void closeEvent(QCloseEvent* event) override;

private slots:
    void filterItems(const QString& text);
    void onWinetricksProcessFinished(const QUuid& taskId, int exitCode, QProcess::ExitStatus exitStatus, const QString& output);
    void onInstallCancelButtonClicked();
    void onLoadComponentsFinished(int exitCode, QProcess::ExitStatus exitStatus, const QString& output);
    void onLoadInstalledComponentsFinished(int exitCode, QProcess::ExitStatus exitStatus, const QString& output);
    void onInstallationComponentsFinished(int exitCode, QProcess::ExitStatus exitStatus, const QString& output);

private:
    void loadComponents();
    void installSelected();
    void parseAndAddLine(const QString& line);
    void resetWidgetsState();
    void updateSelectedComponents();

    QStringList m_selectedComponents;
    Prefix m_prefix;
    QUuid m_loadComponentsTaskId;
    QUuid m_loadInstalledComponentsTaskId;
    QUuid m_installComponentsTaskId;
    QComboBox* m_categoryList;
    QListWidget* m_componentsListWidget;
    QLineEdit* m_searchLineEdit;
    QProgressBar* m_progressBar;
    QPushButton* m_installButton;
    QPushButton* m_closeButton;
    bool m_installationCancelled;
};
}