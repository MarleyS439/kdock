// SPDX-License-Identifier: LicenseRef-KDock-Proprietary
#pragma once

#include <QByteArray>
#include <QString>
#include <QStringList>
#include <QVariantList>
#include <QVector>

#include "containermodel.h"
#include "imagemodel.h"
#include "resourcemodel.h"

// Parsing of `docker ... --format '{{json .}}'` output and translation of the
// English texts the Docker CLI produces into user-facing, localized strings.
// Everything here is pure (no processes), so it can be unit tested.
namespace DockerParser
{
struct EngineInfo {
    QString serverVersion;
    QString operatingSystem;
    QString storageDriver;
    QString rootDir;
};

struct RunOptions {
    QString image;
    QString name;
    QString ports; // "8080:80, 8443:443" (comma or newline separated)
    QString envVars; // "KEY=value, OTHER=1"
    QString volumes; // "/host:/container, name:/data"
    QString restartPolicy; // no | unless-stopped | always | on-failure
    bool autoRemove = false;
};

// One project reported by `docker compose ls --all --format json`.
struct ComposeProjectInfo {
    QString name;
    QString status; // raw, e.g. "running(4)" or "running(2), exited(1)"
    QString configFiles; // absolute path(s); comma-separated when several
};

// Running and total service counts parsed from a compose ls status string.
struct ComposeCounts {
    int running = 0;
    int total = 0;
};

EngineInfo parseInfo(const QByteArray &json);
QVector<ContainerItem> parseContainers(const QByteArray &jsonLines);
QVector<ContainerStats> parseStats(const QByteArray &jsonLines);
QVector<ImageItem> parseImages(const QByteArray &jsonLines);
QVector<ResourceItem> parseVolumes(const QByteArray &jsonLines);
QVector<ResourceItem> parseNetworks(const QByteArray &jsonLines);
QVariantList parseSystemDf(const QByteArray &jsonLines);

// `docker compose ls --format json` prints a JSON array (not one object per line).
QVector<ComposeProjectInfo> parseComposeProjects(const QByteArray &json);
// "running(2), exited(1)" -> {running: 2, total: 3}.
ComposeCounts parseComposeStatusCounts(const QString &status);

// First host port published on all/loopback interfaces ("0.0.0.0:8080->80/tcp" -> 8080), or 0.
int extractFirstHttpPort(const QString &portsText);

// Arguments for `docker run`, without the leading "docker".
QStringList buildRunArgs(const RunOptions &options);

// "3 hours" -> localized duration; unknown text is returned unchanged.
QString humanDuration(const QString &dockerDuration);
// "Up 3 hours (healthy)", "Exited (0) 2 days ago"... -> localized status.
QString humanStatus(const QString &dockerStatus);
// "2 weeks ago" -> localized relative time.
QString humanSince(const QString &dockerSince);
// "Images", "Build Cache"... (docker system df) -> localized label.
QString diskUsageTypeLabel(const QString &dockerType);

// Explains why `docker info` failed, in the user's language.
QString describeDaemonError(int exitCode, const QByteArray &stdErr);
// "<failure>: <reason>" for a failed command; the reason comes from Docker.
QString describeCommandError(const QString &failure, int exitCode, const QByteArray &stdErr);

QString firstNonEmptyLine(const QByteArray &data);
}
