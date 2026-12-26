#include "proton_installation_process.hpp"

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
    connect(reply, &QNetworkReply::downloadProgress, this, [this](qint64 bytesReceived, qint64 bytesTotal) {
        if (bytesTotal > 0) {
            int percent = static_cast<int>((bytesReceived * 100) / bytesTotal);
            if (m_progress != percent) {
                m_progress = percent;
                qInfo().noquote() << QStringLiteral("Installation: \"%1\" — %2%").arg(m_name, QString::number(percent));
                emit progressChanged(m_progress);
            }
        }
    });

    connect(reply, &QNetworkReply::finished, this, &ProtonInstallationProcess::onDownloadFinished);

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

    if (m_tarProcess->state() == QProcess::Running) {
        m_tarProcess->terminate();
        if (!m_tarProcess->waitForFinished()) {
            m_tarProcess->kill();
        }
    }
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

void ProtonInstallationProcess::onDownloadFinished()
{
    if (!m_reply) {
        m_status = Error;
        emit finished(false, tr("Network request was cancelled"));
        return;
    }

    if (m_reply->error() != QNetworkReply::NoError) {
        m_status = Error;
        emit finished(false, m_reply->errorString());
        return;
    }

    extractProton(m_reply->readAll());
}

void ProtonInstallationProcess::extractProton(const QByteArray& data)
{
    m_status = Unpacking;

    auto* tempArchive = new QTemporaryFile(QDir::tempPath() % "/"_L1 % m_proton->name() % "_XXXXXX.tar.gz"_L1, this);
    if (!tempArchive->open()) {
        tempArchive->deleteLater();

        m_status = Error;
        emit finished(false, tr("Cannot create temporary file"));
        return;
    }

    const QString tempArchivePath = tempArchive->fileName();
    tempArchive->setAutoRemove(false);

    tempArchive->write(data);

    tempArchive->close();
    tempArchive->deleteLater();

    if (!m_proton->dir().exists() && !m_proton->dir().mkpath("."_L1)) {
        m_status = Error;
        emit finished(false, tr("Cannot create directory: %1").arg(m_proton->path()));
        return;
    }

    m_tarProcess->setWorkingDirectory(m_proton->path());

    connect(m_tarProcess, &QProcess::finished, this, [this, tempArchivePath](int exitCode) {
        if (QFile::exists(tempArchivePath)) {
            QFile::remove(tempArchivePath);
        }

        if (exitCode == 0) {
            m_status = Installed;
            qInfo() << "Installed:" << m_name;
            emit finished(true);
        } else {
            m_status = Error;
            emit finished(false, tr("Archive extraction error: %1").arg(m_tarProcess->errorString()));
        }
    });

    qInfo() << "Unpacking:" << m_name;
    m_tarProcess->start("tar"_L1, { "-xf"_L1, tempArchivePath, "--strip-components=1"_L1 }); // Extract without subfolder
}