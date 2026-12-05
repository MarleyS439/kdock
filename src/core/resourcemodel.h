// SPDX-License-Identifier: LicenseRef-KDock-Proprietary
#pragma once

#include <QAbstractListModel>
#include <QVector>

struct ResourceItem {
    QString id;
    QString name;
    QString driver;
    QString scope;
    QString detail;
    bool builtIn = false;
};

class ResourceModel : public QAbstractListModel
{
    Q_OBJECT
public:
    enum Roles {
        IdRole = Qt::UserRole + 1,
        NameRole,
        DriverRole,
        ScopeRole,
        DetailRole,
        BuiltInRole,
    };

    explicit ResourceModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;

    void setItems(const QVector<ResourceItem> &items);

private:
    QVector<ResourceItem> m_items;
};
