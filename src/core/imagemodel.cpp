// SPDX-License-Identifier: LicenseRef-KDock-Proprietary
#include "imagemodel.h"

ImageModel::ImageModel(QObject *parent)
    : QAbstractListModel(parent)
{
}

int ImageModel::rowCount(const QModelIndex &parent) const
{
    if (parent.isValid()) {
        return 0;
    }
    return m_items.size();
}

QVariant ImageModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_items.size()) {
        return {};
    }
    const auto &item = m_items.at(index.row());
    switch (role) {
    case IdRole: return item.id;
    case ShortIdRole: return item.shortId;
    case RepositoryRole: return item.repository;
    case TagRole: return item.tag;
    case SizeRole: return item.size;
    case CreatedSinceRole: return item.createdSince;
    default: return {};
    }
}

QHash<int, QByteArray> ImageModel::roleNames() const
{
    return {
        {IdRole, "id"},
        {ShortIdRole, "shortId"},
        {RepositoryRole, "repository"},
        {TagRole, "tag"},
        {SizeRole, "size"},
        {CreatedSinceRole, "createdSince"},
    };
}

void ImageModel::setImages(const QVector<ImageItem> &items)
{
    beginResetModel();
    m_items = items;
    endResetModel();
}
