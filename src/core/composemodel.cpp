// SPDX-License-Identifier: LicenseRef-KDock-Proprietary
#include "composemodel.h"

ComposeModel::ComposeModel(QObject *parent)
    : QAbstractListModel(parent)
{
}

int ComposeModel::rowCount(const QModelIndex &parent) const
{
    if (parent.isValid()) {
        return 0;
    }
    return m_items.size();
}

QVariant ComposeModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_items.size()) {
        return {};
    }
    const auto &item = m_items.at(index.row());
    switch (role) {
    case NameRole: return item.name;
    case ConfigPathRole: return item.configPath;
    case ConfigFilesRole: return item.configFiles;
    case StatusRole: return item.status;
    case RunningCountRole: return item.runningCount;
    case TotalCountRole: return item.totalCount;
    case IsSavedRole: return item.isSaved;
    case FileExistsRole: return item.fileExists;
    case IsActiveRole: return item.runningCount > 0;
    default: return {};
    }
}

QHash<int, QByteArray> ComposeModel::roleNames() const
{
    return {
        {NameRole, "name"},
        {ConfigPathRole, "configPath"},
        {ConfigFilesRole, "configFiles"},
        {StatusRole, "status"},
        {RunningCountRole, "runningCount"},
        {TotalCountRole, "totalCount"},
        {IsSavedRole, "isSaved"},
        {FileExistsRole, "fileExists"},
        {IsActiveRole, "isActive"},
    };
}

void ComposeModel::setItems(const QVector<ComposeItem> &items)
{
    beginResetModel();
    m_items = items;
    endResetModel();
}
