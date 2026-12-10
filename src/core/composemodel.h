// SPDX-License-Identifier: LicenseRef-KDock-Proprietary
#pragma once

#include <QAbstractListModel>
#include <QVector>

// One Docker Compose project (a stack): either discovered from the engine
// (`docker compose ls`) or added by the user from a compose file on disk.
struct ComposeItem {
    QString name;
    QString configPath; // primary (first) compose file, absolute
    QString configFiles; // all compose files, comma-separated
    QString status; // raw status from `docker compose ls`, empty when down
    int runningCount = 0;
    int totalCount = 0;
    bool isSaved = false; // present in the user's saved list
    bool fileExists = false; // the primary compose file is readable on disk
};

class ComposeModel : public QAbstractListModel
{
    Q_OBJECT
public:
    enum Roles {
        NameRole = Qt::UserRole + 1,
        ConfigPathRole,
        ConfigFilesRole,
        StatusRole,
        RunningCountRole,
        TotalCountRole,
        IsSavedRole,
        FileExistsRole,
        IsActiveRole,
    };

    explicit ComposeModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;

    void setItems(const QVector<ComposeItem> &items);
    int count() const { return m_items.size(); }

private:
    QVector<ComposeItem> m_items;
};
