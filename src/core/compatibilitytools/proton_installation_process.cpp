#include "proton_installation_process.hpp"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QTemporaryFile>

#include "core/settings/app_settings.hpp"

using namespace Qt::StringLiterals;
using namespace kisel;

ProtonInstallationProcess::ProtonInstallationProcess(const QString& protonPath, QNetworkReply* reply, QObject* parent)
    : QObject(parent)
    , m_proton(std::make_unique<Proton>(protonPath))
    , m_name(m_proton->name())
    , m_tarProcess(new QProcess(this))
    , m_reply(reply)
    , m_status(Downloading)
{
    const QString safeName = m_name.isEmpty() ? "proton"_L1 : m_name;
    m_archiveFile = new QTemporaryFile(QDir::tempPath() % "/"_L1 % safeName % "_XXXXXX.tar.gz"_L1, this);
    if (m_archiveFile->open()) {
        m_archiveFile->setAutoRemove(false);
        m_archivePath = m_archiveFile->fileName();
    } else {
        qWarning() << "Failed to create temporary archive file:" << m_archiveFile->errorString();
        delete m_archiveFile;
        m_archiveFile = nullptr;
    }

    if (reply != nullptr && m_archiveFile == nullptr) {
        connect(reply, &QNetworkReply::finished, this, &ProtonInstallationProcess::onDownloadFinished);
    } else if (reply != nullptr) {
        connect(reply, &QNetworkReply::downloadProgress, this, [this](qint64 bytesReceived, qint64 bytesTotal) {
            if (bytesTotal > 0) {
                const int percent = static_cast<int>((100.0 * static_cast<double>(bytesReceived)) / static_cast<double>(bytesTotal));
                if (m_progress != percent) {
                    m_progress = percent;
                    qInfo().noquote() << QStringLiteral("Installation: \"%1\" — %2%").arg(m_name, QString::number(percent));
                    emit progressChanged(m_progress);
                }
            }
        });

        connect(reply, &QNetworkReply::readyRead, this, &ProtonInstallationProcess::onReadyRead);
        connect(reply, &QNetworkReply::finished, this, &ProtonInstallationProcess::onDownloadFinished);
    }

    if (APP_SETTINGS->getLoggingEnabled()) {
        m_tarProcess->setProcessChannelMode(QProcess::MergedChannels);
        m_tarProcess->setStandardOutputFile(APP_SETTINGS->logFilePath(), QIODevice::Append);
    }
}

ProtonInstallationProcess::~ProtonInstallationProcess()
{
    if (m_reply) {
        m_reply->disconnect(this);
        m_reply->abort();
        m_reply->deleteLater();
    }

    if (m_tarProcess->state() != QProcess::NotRunning) {
        m_tarProcess->terminate();
        if (!m_tarProcess->waitForFinished(1000)) {
            m_tarProcess->kill();
            m_tarProcess->waitForFinished(1000);
        }
    }

    cleanupArchive();
}

QString ProtonInstallationProcess::name() const
{
    return m_name;
}

ProtonInstallationProcess::Status ProtonInstallationProcess::status() const
{
    return m_status;
}

int ProtonInstallationProcess::progress() const
{
    return m_progress;
}

const QIcon& ProtonInstallationProcess::icon() const
{
    return m_proton->icon();
}

std::unique_ptr<Proton> ProtonInstallationProcess::takeProton()
{
    return std::move(m_proton);
}

void ProtonInstallationProcess::setStatus(Status status)
{
    if (m_status == status) {
        return;
    }
    m_status = status;
    emit statusChanged(m_status);
}

void ProtonInstallationProcess::cleanupArchive()
{
    if (m_archiveFile != nullptr) {
        if (m_archiveFile->isOpen()) {
            m_archiveFile->close();
        }
        delete m_archiveFile;
        m_archiveFile = nullptr;
    }
    if (!m_archivePath.isEmpty()) {
        QFile::remove(m_archivePath);
        m_archivePath.clear();
    }
}

void ProtonInstallationProcess::onReadyRead()
{
    if (!m_reply || m_archiveFile == nullptr) {
        return;
    }

    const QByteArray data = m_reply->readAll();
    if (!data.isEmpty() && m_archiveFile->write(data) != data.size()) {
        qCritical() << "Failed to write archive data to the temporary file:" << m_archiveFile->errorString();
        m_reply->abort();
    }
}

void ProtonInstallationProcess::onDownloadFinished()
{
    if (!m_reply) {
        setStatus(Error);
        cleanupArchive();
        emit finished(false, tr("Network request was cancelled"));
        return;
    }

    if (m_archiveFile != nullptr) {
        const QByteArray remaining = m_reply->readAll();
        if (!remaining.isEmpty()) {
            m_archiveFile->write(remaining);
        }
        m_archiveFile->flush();
        m_archiveFile->close();
    }

    if (m_reply->error() != QNetworkReply::NoError) {
        setStatus(Error);
        cleanupArchive();
        emit finished(false, m_reply->errorString());
        return;
    }

    if (m_archivePath.isEmpty() || !QFileInfo::exists(m_archivePath)) {
        setStatus(Error);
        cleanupArchive();
        emit finished(false, tr("Cannot create temporary file"));
        return;
    }

    extractProton(m_archivePath);
}

void ProtonInstallationProcess::extractProton(const QString& archivePath)
{
    setStatus(Unpacking);

    if (!m_proton->dir().exists() && !m_proton->dir().mkpath("."_L1)) {
        setStatus(Error);
        cleanupArchive();
        emit finished(false, tr("Cannot create directory: %1").arg(m_proton->path()));
        return;
    }

    m_tarProcess->setWorkingDirectory(m_proton->path());

    connect(m_tarProcess, &QProcess::finished, this, [this](int exitCode, QProcess::ExitStatus exitStatus) {
        cleanupArchive();
        if (exitCode == 0 && exitStatus == QProcess::NormalExit) {
            setStatus(Installed);
            qInfo() << "Installed:" << m_name;
            emit finished(true);
        } else {
            setStatus(Error);
            emit finished(false, tr("Archive extraction error: %1").arg(m_tarProcess->errorString()));
        }
    });

    connect(m_tarProcess, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart) {
            cleanupArchive();
            setStatus(Error);
            emit finished(false, tr("Archive extraction error: %1").arg(m_tarProcess->errorString()));
        }
    });

    qInfo() << "Unpacking:" << m_name;
    m_tarProcess->start("tar"_L1, { "-xf"_L1, archivePath, "--strip-components=1"_L1 }); // Extract without subfolder
}
