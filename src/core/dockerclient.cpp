// SPDX-License-Identifier: LicenseRef-KDock-Proprietary
#include "dockerclient.h"

#include "dockerparser.h"
#include "sampledata.h"

#include <KLocalizedString>

#include <QDesktopServices>
#include <QJsonDocument>
#include <QStandardPaths>
#include <QUrl>

using DockerParser::describeCommandError;
using DockerParser::firstNonEmptyLine;

DockerClient::DockerClient(bool sampleData, QObject *parent)
    : QObject(parent)
    , m_containers(new ContainerModel(this))
    , m_images(new ImageModel(this))
    , m_volumes(new ResourceModel(this))
    , m_networks(new ResourceModel(this))
    , m_refreshTimer(new QTimer(this))
    , m_sampleData(sampleData)
{
    m_refreshTimer->setInterval(5000);
    connect(m_refreshTimer, &QTimer::timeout, this, &DockerClient::refreshAll);
    m_refreshTimer->start();

    refreshAll();
}

DockerClient::~DockerClient()
{
    stopLogs();
    if (m_pullProcess) {
        m_pullProcess->kill();
        m_pullProcess->waitForFinished(1000);
    }
}

void DockerClient::runDockerCommand(const QStringList &args, CommandCallback callback, bool trackBusy)
{
    if (trackBusy) {
        ++m_activeJobs;
        if (m_activeJobs == 1) {
            Q_EMIT busyChanged();
        }
    }
    const auto finish = [this, trackBusy](const CommandCallback &cb, int exitCode, const QByteArray &out, const QByteArray &err) {
        if (trackBusy && m_activeJobs > 0) {
            --m_activeJobs;
            if (m_activeJobs == 0) {
                Q_EMIT busyChanged();
            }
        }
        if (cb) {
            cb(exitCode, out, err);
        }
    };

    if (m_sampleData) {
        const SampleData::Reply reply = SampleData::respond(args);
        QTimer::singleShot(0, this, [finish, callback = std::move(callback), reply]() {
            finish(callback, reply.exitCode, reply.stdOut, reply.stdErr);
        });
        return;
    }

    auto *proc = new QProcess(this);
    connect(proc, &QProcess::finished, this, [proc, callback, finish](int exitCode, QProcess::ExitStatus) {
        const QByteArray out = proc->readAllStandardOutput();
        const QByteArray err = proc->readAllStandardError();
        proc->deleteLater();
        finish(callback, exitCode, out, err);
    });
    connect(proc, &QProcess::errorOccurred, this, [proc, callback, finish](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart) {
            proc->deleteLater();
            // -1: the docker executable is missing (see DockerParser::describe*Error).
            finish(callback, -1, {}, {});
        }
    });
    proc->start(QStringLiteral("docker"), args);
}

void DockerClient::runSimpleAction(const QStringList &args, const QString &successMessage, const QString &failureMessage)
{
    runDockerCommand(args, [this, successMessage, failureMessage](int exitCode, const QByteArray &, const QByteArray &err) {
        if (exitCode == 0) {
            const QString message = m_sampleData ? i18nc("%1 is a success message", "%1 (sample data: nothing was changed)", successMessage) : successMessage;
            Q_EMIT toastRequested(message, QStringLiteral("positive"));
            refreshAll();
        } else {
            Q_EMIT toastRequested(describeCommandError(failureMessage, exitCode, err), QStringLiteral("negative"));
        }
    });
}

void DockerClient::refreshAll()
{
    runDockerCommand({QStringLiteral("info"), QStringLiteral("--format"), QStringLiteral("{{json .}}")},
                     [this](int exitCode, const QByteArray &out, const QByteArray &err) {
        if (exitCode != 0) {
            m_daemonRunning = false;
            m_daemonError = DockerParser::describeDaemonError(exitCode, err);
            m_containers->setContainers({});
            m_images->setImages({});
            m_volumes->setItems({});
            m_networks->setItems({});
            m_runningCount = 0;
            m_pausedCount = 0;
            m_stoppedCount = 0;
            m_totalContainers = 0;
            m_diskUsageItems.clear();
            Q_EMIT stateChanged();
            Q_EMIT countsChanged();
            Q_EMIT diskUsageChanged();
            return;
        }

        const auto info = DockerParser::parseInfo(out);
        m_daemonRunning = true;
        m_daemonError.clear();
        m_dockerVersion = info.serverVersion;
        m_serverOs = info.operatingSystem;
        m_storageDriver = info.storageDriver;
        m_rootDir = info.rootDir;
        Q_EMIT stateChanged();

        fetchContainers();
        fetchImages();
        fetchVolumes();
        fetchNetworks();
        fetchSystemDf();
    }, false);
}

void DockerClient::fetchContainers()
{
    runDockerCommand({QStringLiteral("ps"), QStringLiteral("-a"), QStringLiteral("--no-trunc"), QStringLiteral("--format"), QStringLiteral("{{json .}}")},
                     [this](int exitCode, const QByteArray &out, const QByteArray &) {
        if (exitCode != 0) {
            return;
        }
        const QVector<ContainerItem> list = DockerParser::parseContainers(out);
        int running = 0;
        int paused = 0;
        int stopped = 0;
        for (const auto &item : list) {
            if (item.state == QLatin1String("running")) {
                ++running;
            } else if (item.state == QLatin1String("paused")) {
                ++paused;
            } else {
                ++stopped;
            }
        }

        m_runningCount = running;
        m_pausedCount = paused;
        m_stoppedCount = stopped;
        m_totalContainers = list.size();
        m_containers->setContainers(list);
        Q_EMIT countsChanged();

        if (running > 0) {
            refreshStats();
        }
    }, false);
}

void DockerClient::refreshStats()
{
    if (!m_daemonRunning || m_runningCount == 0) {
        return;
    }
    runDockerCommand({QStringLiteral("stats"), QStringLiteral("--no-stream"), QStringLiteral("--no-trunc"), QStringLiteral("--format"), QStringLiteral("{{json .}}")},
                     [this](int exitCode, const QByteArray &out, const QByteArray &) {
        if (exitCode == 0) {
            m_containers->updateStats(DockerParser::parseStats(out));
        }
    }, false);
}

void DockerClient::fetchImages()
{
    runDockerCommand({QStringLiteral("images"), QStringLiteral("--no-trunc"), QStringLiteral("--format"), QStringLiteral("{{json .}}")},
                     [this](int exitCode, const QByteArray &out, const QByteArray &) {
        if (exitCode == 0) {
            m_images->setImages(DockerParser::parseImages(out));
            Q_EMIT countsChanged();
        }
    }, false);
}

void DockerClient::fetchVolumes()
{
    runDockerCommand({QStringLiteral("volume"), QStringLiteral("ls"), QStringLiteral("--format"), QStringLiteral("{{json .}}")},
                     [this](int exitCode, const QByteArray &out, const QByteArray &) {
        if (exitCode == 0) {
            m_volumes->setItems(DockerParser::parseVolumes(out));
            Q_EMIT countsChanged();
        }
    }, false);
}

void DockerClient::fetchNetworks()
{
    runDockerCommand({QStringLiteral("network"), QStringLiteral("ls"), QStringLiteral("--no-trunc"), QStringLiteral("--format"), QStringLiteral("{{json .}}")},
                     [this](int exitCode, const QByteArray &out, const QByteArray &) {
        if (exitCode == 0) {
            m_networks->setItems(DockerParser::parseNetworks(out));
            Q_EMIT countsChanged();
        }
    }, false);
}

void DockerClient::fetchSystemDf()
{
    runDockerCommand({QStringLiteral("system"), QStringLiteral("df"), QStringLiteral("--format"), QStringLiteral("{{json .}}")},
                     [this](int exitCode, const QByteArray &out, const QByteArray &) {
        if (exitCode == 0) {
            m_diskUsageItems = DockerParser::parseSystemDf(out);
            Q_EMIT diskUsageChanged();
        }
    }, false);
}

void DockerClient::startDaemon()
{
    if (m_sampleData) {
        Q_EMIT toastRequested(i18n("Not available with sample data"), QStringLiteral("information"));
        return;
    }

    auto *proc = new QProcess(this);
    ++m_activeJobs;
    Q_EMIT busyChanged();

    const auto done = [this, proc](int exitCode, const QByteArray &err) {
        proc->deleteLater();
        if (m_activeJobs > 0) {
            --m_activeJobs;
            Q_EMIT busyChanged();
        }
        if (exitCode == 0) {
            Q_EMIT toastRequested(i18n("Docker service started"), QStringLiteral("positive"));
            QTimer::singleShot(600, this, &DockerClient::refreshAll);
        } else if (exitCode == -1) {
            Q_EMIT toastRequested(i18n("Could not start the Docker service: pkexec (polkit) was not found"), QStringLiteral("negative"));
        } else {
            // 126/127: the polkit authentication dialog was dismissed or failed.
            const QString reason = (exitCode == 126 || exitCode == 127) ? i18n("authorization was not granted") : firstNonEmptyLine(err);
            Q_EMIT toastRequested(reason.isEmpty() ? i18n("Could not start the Docker service") : i18nc("%1 is the reason", "Could not start the Docker service: %1", reason),
                                  QStringLiteral("negative"));
        }
    };

    connect(proc, &QProcess::finished, this, [proc, done](int exitCode, QProcess::ExitStatus) {
        done(exitCode, proc->readAllStandardError());
    });
    connect(proc, &QProcess::errorOccurred, this, [done](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart) {
            done(-1, {});
        }
    });

    proc->start(QStringLiteral("pkexec"), {QStringLiteral("systemctl"), QStringLiteral("start"), QStringLiteral("docker")});
}

void DockerClient::startContainer(const QString &id, const QString &name)
{
    runSimpleAction({QStringLiteral("start"), id}, i18n("Started %1", name), i18n("Could not start %1", name));
}

void DockerClient::stopContainer(const QString &id, const QString &name)
{
    runSimpleAction({QStringLiteral("stop"), id}, i18n("Stopped %1", name), i18n("Could not stop %1", name));
}

void DockerClient::restartContainer(const QString &id, const QString &name)
{
    runSimpleAction({QStringLiteral("restart"), id}, i18n("Restarted %1", name), i18n("Could not restart %1", name));
}

void DockerClient::pauseContainer(const QString &id, const QString &name)
{
    runSimpleAction({QStringLiteral("pause"), id}, i18n("Paused %1", name), i18n("Could not pause %1", name));
}

void DockerClient::unpauseContainer(const QString &id, const QString &name)
{
    runSimpleAction({QStringLiteral("unpause"), id}, i18n("Resumed %1", name), i18n("Could not resume %1", name));
}

void DockerClient::removeContainer(const QString &id, const QString &name, bool force)
{
    QStringList args{QStringLiteral("rm")};
    if (force) {
        args << QStringLiteral("-f");
    }
    args << id;
    runSimpleAction(args, i18n("Removed container %1", name), i18n("Could not remove container %1", name));
}

void DockerClient::openShell(const QString &id)
{
    if (m_sampleData) {
        Q_EMIT toastRequested(i18n("Not available with sample data"), QStringLiteral("information"));
        return;
    }

    QString terminal = QStandardPaths::findExecutable(QStringLiteral("konsole"));
    if (terminal.isEmpty()) {
        terminal = QStandardPaths::findExecutable(QStringLiteral("x-terminal-emulator"));
    }
    if (terminal.isEmpty()) {
        Q_EMIT toastRequested(i18n("No terminal found. Install Konsole to open a shell in a container."), QStringLiteral("negative"));
        return;
    }

    const QString shellCmd = QStringLiteral("command -v bash >/dev/null 2>&1 && exec bash || exec sh");
    const bool started = QProcess::startDetached(terminal, {
        QStringLiteral("-e"),
        QStringLiteral("docker"),
        QStringLiteral("exec"),
        QStringLiteral("-it"),
        id,
        QStringLiteral("/bin/sh"),
        QStringLiteral("-c"),
        shellCmd
    });
    if (!started) {
        Q_EMIT toastRequested(i18n("Could not open the terminal"), QStringLiteral("negative"));
    }
}

void DockerClient::openLogs(const QString &id, const QString &name)
{
    stopLogs();
    m_logsText.clear();
    m_logsContainerName = name;

    if (m_sampleData) {
        m_logsText = SampleData::logs(name);
        Q_EMIT logsChanged();
        return;
    }

    auto *proc = new QProcess(this);
    m_logsProcess = proc;
    proc->setProcessChannelMode(QProcess::MergedChannels);

    connect(proc, &QProcess::readyReadStandardOutput, this, [this, proc]() {
        const QString chunk = QString::fromUtf8(proc->readAllStandardOutput());
        if (!chunk.isEmpty()) {
            m_logsText.append(chunk);
            if (m_logsText.size() > 250000) {
                m_logsText = m_logsText.right(200000);
            }
            Q_EMIT logsChanged();
        }
    });

    connect(proc, &QProcess::finished, this, [this, proc](int, QProcess::ExitStatus) {
        if (m_logsProcess == proc) {
            m_logsProcess = nullptr;
            Q_EMIT logsChanged();
        }
        proc->deleteLater();
    });

    connect(proc, &QProcess::errorOccurred, this, [this, proc](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart && m_logsProcess == proc) {
            m_logsProcess = nullptr;
            m_logsText = i18n("Could not read the logs: the \"docker\" command was not found.");
            Q_EMIT logsChanged();
            proc->deleteLater();
        }
    });

    Q_EMIT logsChanged();
    proc->start(QStringLiteral("docker"), {QStringLiteral("logs"), QStringLiteral("-f"), QStringLiteral("--tail"), QStringLiteral("300"), id});
}

void DockerClient::stopLogs()
{
    if (m_logsProcess) {
        m_logsProcess->kill();
        m_logsProcess->waitForFinished(500);
        m_logsProcess->deleteLater();
        m_logsProcess = nullptr;
        Q_EMIT logsChanged();
    }
}

void DockerClient::clearLogs()
{
    m_logsText.clear();
    Q_EMIT logsChanged();
}

void DockerClient::inspectTarget(const QString &target, const QString &title)
{
    runDockerCommand({QStringLiteral("inspect"), target}, [this, title](int exitCode, const QByteArray &out, const QByteArray &err) {
        if (exitCode == 0) {
            const auto doc = QJsonDocument::fromJson(out);
            m_inspectTitle = title;
            m_inspectText = doc.isNull() ? QString::fromUtf8(out) : QString::fromUtf8(doc.toJson(QJsonDocument::Indented));
            Q_EMIT inspectChanged();
            Q_EMIT inspectReady();
        } else {
            Q_EMIT toastRequested(describeCommandError(i18n("Could not inspect %1", title), exitCode, err), QStringLiteral("negative"));
        }
    });
}

void DockerClient::runContainer(const QString &image,
                                const QString &name,
                                const QString &ports,
                                const QString &envVars,
                                const QString &volumes,
                                const QString &restartPolicy,
                                bool autoRemove)
{
    const QString imageName = image.trimmed();
    if (imageName.isEmpty()) {
        Q_EMIT toastRequested(i18n("Image name is required"), QStringLiteral("negative"));
        return;
    }

    DockerParser::RunOptions options;
    options.image = imageName;
    options.name = name;
    options.ports = ports;
    options.envVars = envVars;
    options.volumes = volumes;
    options.restartPolicy = restartPolicy;
    options.autoRemove = autoRemove;
    runSimpleAction(DockerParser::buildRunArgs(options), i18n("Container started from %1", imageName), i18n("Could not run a container from %1", imageName));
}

void DockerClient::pullImage(const QString &imageName)
{
    const QString trimmed = imageName.trimmed();
    if (trimmed.isEmpty()) {
        return;
    }
    if (m_pullProcess) {
        Q_EMIT toastRequested(i18n("Another pull is already in progress"), QStringLiteral("information"));
        return;
    }

    m_pullOutput = i18n("Pulling %1…", trimmed) + QLatin1Char('\n');

    if (m_sampleData) {
        m_pullOutput += SampleData::pullOutput(trimmed);
        Q_EMIT pullChanged();
        Q_EMIT toastRequested(i18nc("%1 is a success message", "%1 (sample data: nothing was changed)", i18n("Pulled %1", trimmed)), QStringLiteral("positive"));
        return;
    }

    auto *proc = new QProcess(this);
    m_pullProcess = proc;
    proc->setProcessChannelMode(QProcess::MergedChannels);
    Q_EMIT pullChanged();

    connect(proc, &QProcess::readyReadStandardOutput, this, [this, proc]() {
        m_pullOutput.append(QString::fromUtf8(proc->readAllStandardOutput()));
        Q_EMIT pullChanged();
    });

    connect(proc, &QProcess::finished, this, [this, proc, trimmed](int exitCode, QProcess::ExitStatus) {
        if (m_pullProcess == proc) {
            m_pullProcess = nullptr;
        }
        proc->deleteLater();
        Q_EMIT pullChanged();
        if (exitCode == 0) {
            Q_EMIT toastRequested(i18n("Pulled %1", trimmed), QStringLiteral("positive"));
            refreshAll();
        } else {
            const auto lines = m_pullOutput.trimmed().split(QLatin1Char('\n'));
            Q_EMIT toastRequested(describeCommandError(i18n("Failed to pull %1", trimmed), exitCode, lines.isEmpty() ? QByteArray() : lines.last().toUtf8()),
                                  QStringLiteral("negative"));
        }
    });

    connect(proc, &QProcess::errorOccurred, this, [this, proc, trimmed](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart && m_pullProcess == proc) {
            m_pullProcess = nullptr;
            proc->deleteLater();
            Q_EMIT pullChanged();
            Q_EMIT toastRequested(describeCommandError(i18n("Failed to pull %1", trimmed), -1, {}), QStringLiteral("negative"));
        }
    });

    proc->start(QStringLiteral("docker"), {QStringLiteral("pull"), trimmed});
}

void DockerClient::removeImage(const QString &id, const QString &label, bool force)
{
    QStringList args{QStringLiteral("rmi")};
    if (force) {
        args << QStringLiteral("-f");
    }
    args << id;
    runSimpleAction(args, i18n("Removed image %1", label), i18n("Could not remove image %1", label));
}

void DockerClient::removeVolume(const QString &name)
{
    runSimpleAction({QStringLiteral("volume"), QStringLiteral("rm"), name}, i18n("Removed volume %1", name), i18n("Could not remove volume %1", name));
}

void DockerClient::pruneVolumes()
{
    runSimpleAction({QStringLiteral("volume"), QStringLiteral("prune"), QStringLiteral("-f")}, i18n("Pruned unused volumes"), i18n("Could not prune volumes"));
}

void DockerClient::removeNetwork(const QString &id, const QString &name)
{
    runSimpleAction({QStringLiteral("network"), QStringLiteral("rm"), id}, i18n("Removed network %1", name), i18n("Could not remove network %1", name));
}

void DockerClient::pruneNetworks()
{
    runSimpleAction({QStringLiteral("network"), QStringLiteral("prune"), QStringLiteral("-f")}, i18n("Pruned unused networks"), i18n("Could not prune networks"));
}

void DockerClient::pruneSystem()
{
    runSimpleAction({QStringLiteral("system"), QStringLiteral("prune"), QStringLiteral("-f")},
                    i18n("Pruned unused Docker resources"),
                    i18n("Could not prune Docker resources"));
}

void DockerClient::openUrl(const QString &url)
{
    // Only local web ports published by containers are opened from the UI.
    const QUrl target(url);
    if (target.scheme() != QLatin1String("http") || target.host() != QLatin1String("localhost")) {
        return;
    }
    if (m_sampleData) {
        Q_EMIT toastRequested(i18n("Not available with sample data"), QStringLiteral("information"));
        return;
    }
    QDesktopServices::openUrl(target);
}
