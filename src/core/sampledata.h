// SPDX-License-Identifier: LicenseRef-KDock-Proprietary
#pragma once

#include <QByteArray>
#include <QString>
#include <QStringList>

// Built-in sample Docker host used by `kdock --mock` and by the screenshot
// mode: answers the same `docker ...` commands the app runs, with neutral,
// made-up containers, images, volumes and networks. Nothing is executed.
namespace SampleData
{
struct Reply {
    int exitCode = 0;
    QByteArray stdOut;
    QByteArray stdErr;
};

// Output that `docker <args>` would print on the sample host.
Reply respond(const QStringList &args);

// Recent log lines for a sample container.
QString logs(const QString &containerName);

// Output of a successful `docker pull <image>`.
QString pullOutput(const QString &image);

// Container used for the "logs" screenshot.
QString logsTargetId();
QString logsTargetName();
}
