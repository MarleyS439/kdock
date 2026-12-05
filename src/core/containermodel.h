// SPDX-License-Identifier: LicenseRef-KDock-Proprietary
#pragma once

#include <QAbstractListModel>
#include <QVector>

struct ContainerItem {
    QString id;
    QString shortId;
    QString name;
    QString image;
    QString state;
    QString status;
    QString ports;
    QString createdAt;
    QString composeProject;
    QString composeService;
    QString cpuPerc;
    QString memUsage;
    QString memPerc;
    QString netIO;
    QString blockIO;
    int primaryHttpPort = 0;
};

struct ContainerStats {
    QString id;
    QString cpuPerc;
    QString memUsage;
    QString memPerc;
    QString netIO;
    QString blockIO;
};

class ContainerModel : public QAbstractListModel
{
    Q_OBJECT
public:
    enum Roles {
        IdRole = Qt::UserRole + 1,
        ShortIdRole,
        NameRole,
        ImageRole,
        StateRole,
        StatusRole,
        PortsRole,
        CreatedAtRole,
        ComposeProjectRole,
        ComposeServiceRole,
        CpuPercRole,
        MemUsageRole,
        MemPercRole,
        NetIORole,
        BlockIORole,
        PrimaryHttpPortRole,
    };

    explicit ContainerModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;

    void setContainers(const QVector<ContainerItem> &items);
    void updateStats(const QVector<ContainerStats> &stats);
    const QVector<ContainerItem> &items() const { return m_items; }

private:
    QVector<ContainerItem> m_items;
};
