#pragma once

#include <QNetworkReply>
#include <QProcess>

#include "ct.hpp"

namespace kisel {
class CtInstallationProcess : public QObject {
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(CtInstallationProcess)

public:
    enum Status {
        Downloading,
        Unpacking,
        Installed,
        Error,
    };

    explicit CtInstallationProcess(const QString& ctPath, QNetworkReply* reply, QObject* parent = nullptr);
    ~CtInstallationProcess() override;

    [[nodiscard]] QString name() const;
    [[nodiscard]] Status status() const;
    [[nodiscard]] int progress() const;
    [[nodiscard]] const QIcon& icon() const;
    [[nodiscard]] std::unique_ptr<Ct> takeCt();

signals:
    void progressChanged(int percent);
    void statusChanged(kisel::CtInstallationProcess::Status status);
    void finished(bool success, const QString& errorText = "");

private slots:
    void onDownloadFinished();

private:
    void extractCt(const QByteArray& data);

    std::unique_ptr<Ct> m_ct;
    const QString m_name;
    QNetworkReply* m_reply;
    QProcess* m_tarProcess;
    int m_progress = 0;
    Status m_status;
};
}