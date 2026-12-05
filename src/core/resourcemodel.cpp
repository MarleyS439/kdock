// SPDX-License-Identifier: LicenseRef-KDock-Proprietary
#include "resourcemodel.h"

ResourceModel::ResourceModel(QObject *parent)
    : QAbstractListModel(parent)
{
}

int ResourceModel::rowCount(const QModelIndex &parent) const
{
    if (parent.isValid()) {
        return 0;
    }
    return m_items.size();
}

QVariant ResourceModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_items.size()) {
        return {};
    }
    const auto &item = m_items.at(index.row());
    switch (role) {
    case IdRole: return item.id;
    case NameRole: return item.name;
    case DriverRole: return item.driver;
    case ScopeRole: return item.scope;
    case DetailRole: return item.detail;
    case BuiltInRole: return item.builtIn;
    default: return {};
    }
}

QHash<int, QByteArray> ResourceModel::roleNames() const
{
    return {
        {IdRole, "id"},
        {NameRole, "name"},
        {DriverRole, "driver"},
        {ScopeRole, "scope"},
        {DetailRole, "detail"},
        {BuiltInRole, "builtIn"},
    };
}

void ResourceModel::setItems(const QVector<ResourceItem> &items)
{
    beginResetModel();
    m_items = items;
    endResetModel();
}
