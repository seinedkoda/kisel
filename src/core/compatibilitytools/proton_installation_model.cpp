#include "proton_installation_model.hpp"

#include <QDateTime>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkReply>
#include <QTemporaryFile>
#include <algorithm>
#include <ranges>

#include "core/appsystem/app_system.hpp"
#include "core/compatibilitytools/proton_installation_process.hpp"
#include "core/settings/app_settings.hpp"

using namespace Qt::StringLiterals;
using namespace kisel;

ProtonInstallationModel::ProtonInstallationModel(QObject* parent)
    : QAbstractTableModel(parent)
{
}

int ProtonInstallationModel::rowCount(const QModelIndex& parent) const
{
    Q_UNUSED(parent)
    return static_cast<int>(m_processes.count());
}

int ProtonInstallationModel::columnCount(const QModelIndex& parent) const
{
    Q_UNUSED(parent)
    return 2;
}

Qt::ItemFlags ProtonInstallationModel::flags(const QModelIndex& index) const
{
    if (!index.isValid()) {
        return Qt::NoItemFlags;
    }

    return Qt::ItemIsEnabled | Qt::ItemIsSelectable;
}

QVariant ProtonInstallationModel::data(const QModelIndex& index, int role) const
{
    if (!index.isValid()) {
        return { };
    }

    int column = index.column();
    const ProtonInstallationProcess* process = m_processes.at(index.row());

    switch (role) {
    case Qt::DisplayRole:
        if (column == StatusColumn) {
            switch (process->status()) {
            case ProtonInstallationProcess::Downloading:
                return tr("Downloading");
            case ProtonInstallationProcess::Unpacking:
                return tr("Unpacking");
            case ProtonInstallationProcess::Installed:
                return tr("Installed");
            default:
                return tr("Error");
            }
        }
        return process->name();
    case Qt::DecorationRole:
        if (column == DisplayColumn) {
            return process->icon();
        }
        return { };
    case StatusRole:
        return process->status();
    case ProgressRole:
        return process->progress();
    default:
        return { };
    }
}

QVariant ProtonInstallationModel::headerData(int section, Qt::Orientation orientation, int role) const
{
    if (role != Qt::DisplayRole || orientation != Qt::Horizontal) {
        return { };
    }

    switch (section) {
    case DisplayColumn:
        return tr("Name");
    case StatusColumn:
        return tr("Status");
    default:
        return { };
    }
}

const ProtonInstallationProcess* ProtonInstallationModel::processAtRow(int row) const
{
    if (row >= 0 && std::cmp_less(row, m_processes.size())) {
        return m_processes.at(row);
    }

    return nullptr;
}

QString ProtonInstallationModel::defaultProtonSource()
{
    if (APP_SETTINGS->deviceSupportsModernVulkan()) {
        return "Proton-GE (Github)"_L1;
    }
    return "Proton-CachyOS (Github)"_L1;
}

const QMap<QString, QUrl>& ProtonInstallationModel::protonSourceMap()
{
    static QMap<QString, QUrl> map {
        { "Proton-GE (Github)"_L1, QUrl("https://api.github.com/repos/GloriousEggroll/proton-ge-custom/releases?per_page=10"_L1) },
        { "Proton-CachyOS (Github)"_L1, QUrl("https://api.github.com/repos/CachyOS/proton-cachyos/releases?per_page=10"_L1) },
    };
    return map;
}

void ProtonInstallationModel::fetchReleases(const QString& sourceName)
{
    if (!protonSourceMap().contains(sourceName)) {
        return;
    }

    if (m_releasesReply) {
        m_releasesReply->disconnect(this);
        m_releasesReply->abort();
        m_releasesReply->deleteLater();
        m_releasesReply = nullptr;
    }
    m_releasesList.clear();

    const QUrl sourceUrl(protonSourceMap().value(sourceName));
    QNetworkRequest request(sourceUrl);
    request.setHeader(QNetworkRequest::UserAgentHeader, "kisel");
    request.setRawHeader("Accept", "application/vnd.github+json");
    QNetworkReply* reply = m_networkManager.get(request);
    m_releasesReply = reply;

    connect(reply, &QNetworkReply::finished, this, [this, reply] {
        if (m_releasesReply != reply) {
            reply->deleteLater();
            return;
        }
        m_releasesReply = nullptr;
        reply->deleteLater();

        if (reply->error() != QNetworkReply::NoError) {
            m_releasesList.clear();
            emit releasesUpdated(false, reply->errorString());
            return;
        }

        QJsonDocument jsonDoc = QJsonDocument::fromJson(reply->readAll());

        if (!jsonDoc.isArray()) {
            m_releasesList.clear();
            emit releasesUpdated(false, tr("Invalid response format from Server API"));
            return;
        }

        parseReleasesArray(jsonDoc.array());
        emit releasesUpdated(true, { });
    });
}

const QList<ProtonInstallationModel::ProtonRelease>& ProtonInstallationModel::releasesList() const
{
    return m_releasesList;
}

void ProtonInstallationModel::addToInstallation(const QUrl& url, const QString& installationPath)
{
    if (url.isEmpty() || installationPath.isEmpty()) {
        return;
    }

    QDir installationDir(QFileInfo(installationPath).dir());
    if (!installationDir.exists() && !installationDir.mkpath("."_L1)) {
        emit installationError(tr("Failed to create the installation directory: %1").arg(installationDir.path()));
        return;
    }

    QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::UserAgentHeader, "kisel");
    request.setRawHeader("Accept", "application/vnd.github+json");
    QNetworkReply* reply = m_networkManager.get(request);

    auto* process = new ProtonInstallationProcess(installationPath, reply, this);

    const int insertRow = static_cast<int>(m_processes.size());
    beginInsertRows({ }, insertRow, insertRow);
    m_processes.append(process);
    endInsertRows();

    connect(process, &ProtonInstallationProcess::destroyed, this, [this, process] {
        if (m_processes.contains(process)) {
            int removeRow = static_cast<int>(m_processes.indexOf(process));
            if (removeRow > -1) {
                beginRemoveRows({ }, removeRow, removeRow);
                m_processes.removeAt(removeRow);
                endRemoveRows();
            }
        }
    });

    connect(process, &ProtonInstallationProcess::progressChanged, this, [this, process](int percent) {
        Q_UNUSED(percent)
        const int row = static_cast<int>(m_processes.indexOf(process));
        if (row < 0) {
            return;
        }
        QModelIndex idx = index(row, StatusColumn);
        emit dataChanged(idx, idx, { ProgressRole });
    });

    connect(process, &ProtonInstallationProcess::statusChanged, this, [this, process](ProtonInstallationProcess::Status status) {
        Q_UNUSED(status)
        const int row = static_cast<int>(m_processes.indexOf(process));
        if (row < 0) {
            return;
        }
        QModelIndex idx = index(row, StatusColumn);
        emit dataChanged(idx, idx, { Qt::DisplayRole, StatusRole, ProgressRole });
    });

    connect(process, &ProtonInstallationProcess::finished, this, [this, process](bool success, const QString& errorText) {
        if (success) {
            PROTON_MODEL->add(process->takeProton());
        } else {
            emit installationError(errorText);
        }
        process->deleteLater();
    });
}

void ProtonInstallationModel::removeIndexes(const QModelIndexList& indexes)
{
    std::vector<int> rows;
    rows.reserve(indexes.count());
    for (const QModelIndex& idx : indexes) {
        if (!idx.isValid()) {
            continue;
        }
        if (idx.row() >= 0 && std::cmp_less(idx.row(), m_processes.size())) {
            rows.push_back(idx.row());
        }
    }

    std::ranges::sort(rows);
    rows.erase(std::ranges::unique(rows).begin(), rows.end());

    for (int row : std::views::reverse(rows)) {
        beginRemoveRows({ }, row, row);
        ProtonInstallationProcess* process = m_processes.takeAt(row);
        endRemoveRows();

        process->disconnect(this);
        if (process->status() != ProtonInstallationProcess::Installed) {
            qInfo().noquote() << QStringLiteral("Installation of \"%1\" has been canceled").arg(process->name());
        }
        process->deleteLater();
    }
}

void ProtonInstallationModel::parseReleasesArray(const QJsonArray& releasesArray)
{
    m_releasesList.clear();

    for (const auto& releaseVal : releasesArray) {
        const QJsonObject releaseJsonObject = releaseVal.toObject();

        ProtonRelease release;
        release.tagName = releaseJsonObject.value("tag_name"_L1).toString();
        release.url = findBestAssetUrl(releaseJsonObject.value("assets"_L1).toArray());
        release.publishedAt = QDateTime::fromString(releaseJsonObject.value("published_at"_L1).toString(), Qt::ISODate);

        m_releasesList.append(release);
    }

    std::ranges::sort(m_releasesList, [](const ProtonRelease& a, const ProtonRelease& b) {
        return a.publishedAt > b.publishedAt;
    });
}

QUrl ProtonInstallationModel::findBestAssetUrl(const QJsonArray& assetsArray)
{
    static const QString deviceArch = AppSettings::deviceArchitecture();
    static const bool deviceIsAarch64 = (deviceArch == "aarch64"_L1);
    static const bool deviceIsX86_64 = (deviceArch == "x86_64"_L1);
    static const bool deviceSupportsV3 = AppSettings::deviceHasV3Exstensions();

    QUrl fallbackUrl;

    for (const auto& assetVal : assetsArray) {
        const QJsonObject asset = assetVal.toObject();
        const QString assetName = asset.value("name"_L1).toString();

        const bool isTarball = assetName.endsWith(".tar.gz"_L1) || assetName.endsWith(".tar.xz"_L1);
        if (!isTarball) {
            continue;
        }

        const QString assetArch = architectureFromAssetName(assetName);
        const QString assetUrl = asset.value("browser_download_url"_L1).toString();

        if (deviceIsAarch64 && assetArch == "aarch64"_L1) {
            return assetUrl;
        }

        if (deviceIsX86_64) {
            if (assetArch == "x86_64_v3"_L1 && deviceSupportsV3) {
                return assetUrl;
            }

            if (assetArch == "x86_64"_L1) {
                fallbackUrl = assetUrl;
            }
        }
    }

    return fallbackUrl;
}

QString ProtonInstallationModel::architectureFromAssetName(QStringView assetName)
{
    if (assetName.contains("x86_64_v3"_L1, Qt::CaseInsensitive)) {
        return "x86_64_v3"_L1;
    }

    if (assetName.contains("aarch64"_L1, Qt::CaseInsensitive) || assetName.contains("arm64"_L1, Qt::CaseInsensitive)) {
        return "aarch64"_L1;
    }

    return "x86_64"_L1;
}
