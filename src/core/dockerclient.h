// SPDX-License-Identifier: LicenseRef-KDock-Proprietary
#pragma once

#include <QObject>
#include <QPair>
#include <QPointer>
#include <QProcess>
#include <QTimer>
#include <QVariantList>

#include <functional>

#include "composemodel.h"
#include "containermodel.h"
#include "dockerparser.h"
#include "imagemodel.h"
#include "resourcemodel.h"

class DockerClient : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool daemonRunning READ daemonRunning NOTIFY stateChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(QString daemonError READ daemonError NOTIFY stateChanged)
    Q_PROPERTY(QString dockerVersion READ dockerVersion NOTIFY stateChanged)
    Q_PROPERTY(QString serverOs READ serverOs NOTIFY stateChanged)
    Q_PROPERTY(QString storageDriver READ storageDriver NOTIFY stateChanged)
    Q_PROPERTY(QString rootDir READ rootDir NOTIFY stateChanged)
    Q_PROPERTY(int runningCount READ runningCount NOTIFY countsChanged)
    Q_PROPERTY(int pausedCount READ pausedCount NOTIFY countsChanged)
    Q_PROPERTY(int stoppedCount READ stoppedCount NOTIFY countsChanged)
    Q_PROPERTY(int totalContainers READ totalContainers NOTIFY countsChanged)
    Q_PROPERTY(int imageCount READ imageCount NOTIFY countsChanged)
    Q_PROPERTY(int volumeCount READ volumeCount NOTIFY countsChanged)
    Q_PROPERTY(int networkCount READ networkCount NOTIFY countsChanged)
    Q_PROPERTY(bool sampleData READ sampleData CONSTANT)
    Q_PROPERTY(bool showSampleNotice READ showSampleNotice CONSTANT)
    Q_PROPERTY(QVariantList diskUsageItems READ diskUsageItems NOTIFY diskUsageChanged)

    Q_PROPERTY(QString logsText READ logsText NOTIFY logsChanged)
    Q_PROPERTY(QString logsContainerName READ logsContainerName NOTIFY logsChanged)
    Q_PROPERTY(bool logsStreaming READ logsStreaming NOTIFY logsChanged)

    Q_PROPERTY(QString pullOutput READ pullOutput NOTIFY pullChanged)
    Q_PROPERTY(bool pulling READ pulling NOTIFY pullChanged)

    Q_PROPERTY(QString inspectText READ inspectText NOTIFY inspectChanged)
    Q_PROPERTY(QString inspectTitle READ inspectTitle NOTIFY inspectChanged)

    Q_PROPERTY(QString composeOutput READ composeOutput NOTIFY composeChanged)
    Q_PROPERTY(QString composeTitle READ composeTitle NOTIFY composeChanged)
    Q_PROPERTY(bool composeRunning READ composeRunning NOTIFY composeChanged)
    Q_PROPERTY(int composeProjectCount READ composeProjectCount NOTIFY countsChanged)

    Q_PROPERTY(ContainerModel *containers READ containers CONSTANT)
    Q_PROPERTY(ImageModel *images READ images CONSTANT)
    Q_PROPERTY(ResourceModel *volumes READ volumes CONSTANT)
    Q_PROPERTY(ResourceModel *networks READ networks CONSTANT)
    Q_PROPERTY(ComposeModel *compose READ compose CONSTANT)

public:
    // With sampleData, no docker command is run: the built-in sample host
    // (see sampledata.h) answers instead and actions change nothing.
    explicit DockerClient(bool sampleData = false, QObject *parent = nullptr);
    ~DockerClient() override;

    bool daemonRunning() const { return m_daemonRunning; }
    bool busy() const { return m_activeJobs > 0; }
    QString daemonError() const { return m_daemonError; }
    QString dockerVersion() const { return m_dockerVersion; }
    QString serverOs() const { return m_serverOs; }
    QString storageDriver() const { return m_storageDriver; }
    QString rootDir() const { return m_rootDir; }
    int runningCount() const { return m_runningCount; }
    int pausedCount() const { return m_pausedCount; }
    int stoppedCount() const { return m_stoppedCount; }
    int totalContainers() const { return m_totalContainers; }
    int imageCount() const { return m_images->count(); }
    int volumeCount() const { return m_volumes->rowCount(); }
    int networkCount() const { return m_networks->rowCount(); }
    bool sampleData() const { return m_sampleData; }
    bool showSampleNotice() const { return m_sampleData && m_showSampleNotice; }
    // Hides the "sample data" notice (used for documentation screenshots).
    void setShowSampleNotice(bool show) { m_showSampleNotice = show; }
    QVariantList diskUsageItems() const { return m_diskUsageItems; }

    QString logsText() const { return m_logsText; }
    QString logsContainerName() const { return m_logsContainerName; }
    bool logsStreaming() const { return m_logsProcess != nullptr; }

    QString pullOutput() const { return m_pullOutput; }
    bool pulling() const { return m_pullProcess != nullptr; }

    QString inspectText() const { return m_inspectText; }
    QString inspectTitle() const { return m_inspectTitle; }

    QString composeOutput() const { return m_composeOutput; }
    QString composeTitle() const { return m_composeTitle; }
    bool composeRunning() const { return m_composeProcess != nullptr; }
    int composeProjectCount() const { return m_compose->count(); }

    ContainerModel *containers() const { return m_containers; }
    ImageModel *images() const { return m_images; }
    ResourceModel *volumes() const { return m_volumes; }
    ResourceModel *networks() const { return m_networks; }
    ComposeModel *compose() const { return m_compose; }

    Q_INVOKABLE void refreshAll();
    Q_INVOKABLE void refreshStats();
    Q_INVOKABLE void startDaemon();

    Q_INVOKABLE void startContainer(const QString &id, const QString &name);
    Q_INVOKABLE void stopContainer(const QString &id, const QString &name);
    Q_INVOKABLE void restartContainer(const QString &id, const QString &name);
    Q_INVOKABLE void pauseContainer(const QString &id, const QString &name);
    Q_INVOKABLE void unpauseContainer(const QString &id, const QString &name);
    Q_INVOKABLE void removeContainer(const QString &id, const QString &name, bool force = false);
    Q_INVOKABLE void openShell(const QString &id);

    Q_INVOKABLE void openLogs(const QString &id, const QString &name);
    Q_INVOKABLE void stopLogs();
    Q_INVOKABLE void clearLogs();

    Q_INVOKABLE void inspectTarget(const QString &target, const QString &title);

    Q_INVOKABLE void runContainer(const QString &image,
                                    const QString &name,
                                    const QString &ports,
                                    const QString &envVars,
                                    const QString &volumes,
                                    const QString &restartPolicy,
                                    bool autoRemove);

    Q_INVOKABLE void pullImage(const QString &imageName);
    Q_INVOKABLE void removeImage(const QString &id, const QString &label, bool force = false);

    Q_INVOKABLE void removeVolume(const QString &name);
    Q_INVOKABLE void pruneVolumes();

    Q_INVOKABLE void removeNetwork(const QString &id, const QString &name);
    Q_INVOKABLE void pruneNetworks();

    Q_INVOKABLE void pruneSystem();
    Q_INVOKABLE void openUrl(const QString &url);

    // Docker Compose. configFiles is one path, or several comma-separated.
    Q_INVOKABLE void addComposeFile(const QString &path);
    Q_INVOKABLE void removeSavedComposeFile(const QString &name);
    Q_INVOKABLE void composeUp(const QString &name, const QString &configFiles);
    Q_INVOKABLE void composeStop(const QString &name, const QString &configFiles);
    Q_INVOKABLE void composeStart(const QString &name, const QString &configFiles);
    Q_INVOKABLE void composeRestart(const QString &name, const QString &configFiles);
    Q_INVOKABLE void composeDown(const QString &name, const QString &configFiles, bool removeVolumes);
    Q_INVOKABLE void composePull(const QString &name, const QString &configFiles);
    Q_INVOKABLE void openComposeLogs(const QString &name, const QString &configFiles);
    Q_INVOKABLE void inspectComposeConfig(const QString &name, const QString &configFiles);
    Q_INVOKABLE void clearComposeOutput();

Q_SIGNALS:
    void stateChanged();
    void busyChanged();
    void countsChanged();
    void diskUsageChanged();
    void logsChanged();
    void pullChanged();
    void inspectChanged();
    void inspectReady();
    void composeChanged();
    void composeOperationStarted();
    void toastRequested(const QString &message, const QString &type);

private:
    using CommandCallback = std::function<void(int exitCode, const QByteArray &stdOut, const QByteArray &stdErr)>;

    void runDockerCommand(const QStringList &args, CommandCallback callback, bool trackBusy = true);
    void runSimpleAction(const QStringList &args, const QString &successMessage, const QString &failureMessage);
    void fetchContainers();
    void fetchImages();
    void fetchVolumes();
    void fetchNetworks();
    void fetchSystemDf();
    void fetchComposeProjects();

    // Compose helpers.
    void rebuildComposeModel(const QVector<DockerParser::ComposeProjectInfo> &lsProjects);
    void loadSavedComposeFiles();
    void saveSavedComposeFiles();
    QStringList composeBaseArgs(const QString &name, const QString &configFiles) const;
    void runComposeStream(const QString &name,
                          const QString &configFiles,
                          const QStringList &sub,
                          const QString &title,
                          const QString &successMessage,
                          const QString &failureMessage);
    void startLogsProcess(const QStringList &dockerArgs, const QString &name, const QString &sampleText);

    ContainerModel *m_containers;
    ImageModel *m_images;
    ResourceModel *m_volumes;
    ResourceModel *m_networks;
    ComposeModel *m_compose;
    QTimer *m_refreshTimer;
    bool m_sampleData = false;
    bool m_showSampleNotice = true;

    bool m_daemonRunning = false;
    QString m_daemonError;
    QString m_dockerVersion;
    QString m_serverOs;
    QString m_storageDriver;
    QString m_rootDir;
    int m_runningCount = 0;
    int m_pausedCount = 0;
    int m_stoppedCount = 0;
    int m_totalContainers = 0;
    int m_activeJobs = 0;
    QVariantList m_diskUsageItems;

    QPointer<QProcess> m_logsProcess;
    QString m_logsText;
    QString m_logsContainerName;

    QPointer<QProcess> m_pullProcess;
    QString m_pullOutput;

    QString m_inspectText;
    QString m_inspectTitle;

    // name -> primary compose file path, added by the user and persisted.
    QVector<QPair<QString, QString>> m_savedCompose;
    QPointer<QProcess> m_composeProcess;
    QString m_composeOutput;
    QString m_composeTitle;
};
