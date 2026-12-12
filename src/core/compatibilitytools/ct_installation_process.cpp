#include "ct_installation_process.hpp"

#include <QTemporaryFile>

#include "core/settings/app_settings.hpp"

using namespace Qt::StringLiterals;
using namespace kisel;

CtInstallationProcess::CtInstallationProcess(const QString& ctPath, QNetworkReply* reply, QObject* parent)
    : QObject(parent)
    , m_ct(std::make_unique<Ct>(ctPath))
    , m_name(m_ct->name())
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

    connect(reply, &QNetworkReply::finished, this, &CtInstallationProcess::onDownloadFinished);

    if (APP_SETTINGS->getLoggingEnabled()) {
        m_tarProcess->setProcessChannelMode(QProcess::MergedChannels);
        m_tarProcess->setStandardOutputFile(APP_SETTINGS->logFilePath(), QIODevice::Append);
    }
}

CtInstallationProcess::~CtInstallationProcess()
{
    if (m_reply != nullptr) {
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

QString CtInstallationProcess::name() const
{
    return m_name;
}

CtInstallationProcess::Status CtInstallationProcess::status() const
{
    return m_status;
}

int CtInstallationProcess::progress() const
{
    return m_progress;
}

const QIcon& CtInstallationProcess::icon() const
{
    return m_ct->icon();
}

std::unique_ptr<Ct> CtInstallationProcess::takeCt()
{
    return std::move(m_ct);
}

void CtInstallationProcess::onDownloadFinished()
{
    if (m_reply->error() != QNetworkReply::NoError) {
        m_status = Error;
        emit finished(false, m_reply->errorString());
        return;
    }

    extractCt(m_reply->readAll());
}

void CtInstallationProcess::extractCt(const QByteArray& data)
{
    m_status = Unpacking;

    auto* tempArchive = new QTemporaryFile(QDir::tempPath() % "/"_L1 % m_ct->name() % "_XXXXXX.tar.gz"_L1, this);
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

    if (!m_ct->dir().exists() && !m_ct->dir().mkpath("."_L1)) {
        m_status = Error;
        emit finished(false, tr("Cannot create directory: %1").arg(m_ct->path()));
        return;
    }

    m_tarProcess->setWorkingDirectory(m_ct->path());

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