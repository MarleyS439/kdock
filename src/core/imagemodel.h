// SPDX-License-Identifier: LicenseRef-KDock-Proprietary
#pragma once

#include <QAbstractListModel>
#include <QVector>

struct ImageItem {
    QString id;
    QString shortId;
    QString repository;
    QString tag;
    QString size;
    QString createdSince;
};

class ImageModel : public QAbstractListModel
{
    Q_OBJECT
public:
    enum Roles {
        IdRole = Qt::UserRole + 1,
        ShortIdRole,
        RepositoryRole,
        TagRole,
        SizeRole,
        CreatedSinceRole,
    };

    explicit ImageModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;

    void setImages(const QVector<ImageItem> &items);
    int count() const { return m_items.size(); }

private:
    QVector<ImageItem> m_items;
};
