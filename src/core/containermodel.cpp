// SPDX-License-Identifier: LicenseRef-KDock-Proprietary
#include "containermodel.h"

#include <QHash>

ContainerModel::ContainerModel(QObject *parent)
    : QAbstractListModel(parent)
{
}

int ContainerModel::rowCount(const QModelIndex &parent) const
{
    if (parent.isValid()) {
        return 0;
    }
    return m_items.size();
}

QVariant ContainerModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_items.size()) {
        return {};
    }
    const auto &item = m_items.at(index.row());
    switch (role) {
    case IdRole: return item.id;
    case ShortIdRole: return item.shortId;
    case NameRole: return item.name;
    case ImageRole: return item.image;
    case StateRole: return item.state;
    case StatusRole: return item.status;
    case PortsRole: return item.ports;
    case CreatedAtRole: return item.createdAt;
    case ComposeProjectRole: return item.composeProject;
    case ComposeServiceRole: return item.composeService;
    case CpuPercRole: return item.cpuPerc;
    case MemUsageRole: return item.memUsage;
    case MemPercRole: return item.memPerc;
    case NetIORole: return item.netIO;
    case BlockIORole: return item.blockIO;
    case PrimaryHttpPortRole: return item.primaryHttpPort;
    default: return {};
    }
}

QHash<int, QByteArray> ContainerModel::roleNames() const
{
    return {
        {IdRole, "id"},
        {ShortIdRole, "shortId"},
        {NameRole, "name"},
        {ImageRole, "image"},
        {StateRole, "containerState"},
        {StatusRole, "status"},
        {PortsRole, "ports"},
        {CreatedAtRole, "createdAt"},
        {ComposeProjectRole, "composeProject"},
        {ComposeServiceRole, "composeService"},
        {CpuPercRole, "cpuPerc"},
        {MemUsageRole, "memUsage"},
        {MemPercRole, "memPerc"},
        {NetIORole, "netIO"},
        {BlockIORole, "blockIO"},
        {PrimaryHttpPortRole, "primaryHttpPort"},
    };
}

void ContainerModel::setContainers(const QVector<ContainerItem> &items)
{
    QHash<QString, ContainerItem> prevStats;
    for (const auto &old : m_items) {
        if (!old.cpuPerc.isEmpty() || !old.memUsage.isEmpty()) {
            prevStats.insert(old.id, old);
        }
    }

    beginResetModel();
    m_items = items;
    for (auto &item : m_items) {
        if (item.state == QStringLiteral("running") && prevStats.contains(item.id)) {
            const auto &prev = prevStats.value(item.id);
            item.cpuPerc = prev.cpuPerc;
            item.memUsage = prev.memUsage;
            item.memPerc = prev.memPerc;
            item.netIO = prev.netIO;
            item.blockIO = prev.blockIO;
        }
    }
    endResetModel();
}

void ContainerModel::updateStats(const QVector<ContainerStats> &stats)
{
    QHash<QString, ContainerStats> map;
    for (const auto &s : stats) {
        map.insert(s.id, s);
    }
    for (int i = 0; i < m_items.size(); ++i) {
        auto &item = m_items[i];
        if (map.contains(item.id)) {
            const auto &s = map.value(item.id);
            item.cpuPerc = s.cpuPerc;
            item.memUsage = s.memUsage;
            item.memPerc = s.memPerc;
            item.netIO = s.netIO;
            item.blockIO = s.blockIO;
            const QModelIndex idx = index(i);
            Q_EMIT dataChanged(idx, idx, {CpuPercRole, MemUsageRole, MemPercRole, NetIORole, BlockIORole});
        }
    }
}
