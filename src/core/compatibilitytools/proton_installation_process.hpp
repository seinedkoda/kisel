#pragma once

#include <QNetworkReply>
#include <QPointer>
#include <QProcess>
#include <QTemporaryFile>

#include "proton.hpp"

namespace kisel {
class ProtonInstallationProcess : public QObject {
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(ProtonInstallationProcess)

public:
    enum Status {
        Downloading,
        Unpacking,
        Installed,
        Error,
    };

    explicit ProtonInstallationProcess(const QString& protonPath, QNetworkReply* reply, QObject* parent = nullptr);
    ~ProtonInstallationProcess() override;

    [[nodiscard]] QString name() const;
    [[nodiscard]] Status status() const;
    [[nodiscard]] int progress() const;
    [[nodiscard]] const QIcon& icon() const;
    [[nodiscard]] std::unique_ptr<Proton> takeProton();

signals:
    void progressChanged(int percent);
    void statusChanged(kisel::ProtonInstallationProcess::Status status);
    void finished(bool success, const QString& errorText = "");

private slots:
    void onReadyRead();
    void onDownloadFinished();

private:
    void extractProton(const QString& archivePath);
    void setStatus(Status status);
    void cleanupArchive();

    std::unique_ptr<Proton> m_proton;
    const QString m_name;
    QPointer<QNetworkReply> m_reply;
    QProcess* m_tarProcess;
    QTemporaryFile* m_archiveFile = nullptr;
    QString m_archivePath;
    int m_progress = 0;
    Status m_status;
};
}