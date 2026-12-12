#pragma once

#include <QAbstractTableModel>
#include <QNetworkAccessManager>

#include "core/compatibilitytools/ct_installation_process.hpp"

namespace kisel {
class CtInstallationModel : public QAbstractTableModel {
    Q_OBJECT

public:
    struct CtRelease {
        QString tagName;
        QUrl url;
        QDateTime publishedAt;
    };

    enum Roles {
        StatusRole = Qt::UserRole + 1,
        ProgressRole,
    };

    enum Columns {
        DisplayColumn = 0,
        StatusColumn = 1,
    };

    explicit CtInstallationModel(QObject* parent = nullptr);
    [[nodiscard]] int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    [[nodiscard]] int columnCount(const QModelIndex& parent = QModelIndex()) const override;
    [[nodiscard]] Qt::ItemFlags flags(const QModelIndex& index) const override;
    [[nodiscard]] QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    [[nodiscard]] QVariant headerData(int section, Qt::Orientation orientation, int role = Qt::DisplayRole) const override;

    static QString defaultCtSource();
    static const QMap<QString, QUrl>& ctSourceMap();
    [[nodiscard]] const CtInstallationProcess* processAtRow(int row) const;
    void fetchReleases(const QString& sourceName);
    [[nodiscard]] const QList<CtRelease>& releasesList() const;
    void addToInstallation(const QUrl& url, const QString& installationPath);
    void removeIndexes(const QModelIndexList& indexes);

signals:
    void releasesUpdated(bool success, const QString& errorText);
    void installationError(const QString& errorText);

private:
    void parseReleasesArray(const QJsonArray& releasesArray);
    static QUrl findBestAssetUrl(const QJsonArray& assetsArray);
    static QString architectureFromAssetName(QStringView assetName);

    QList<CtInstallationProcess*> m_processes;
    QNetworkAccessManager m_networkManager;
    QList<CtRelease> m_releasesList;
};
}