// SPDX-License-Identifier: LicenseRef-KDock-Proprietary
#include "sampledata.h"

#include <QCryptographicHash>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

namespace SampleData
{
namespace
{
// Stable, made-up 64-character IDs.
QString fakeId(const QString &seed)
{
    return QString::fromLatin1(QCryptographicHash::hash(("kdock-sample:" + seed).toUtf8(), QCryptographicHash::Sha256).toHex());
}

struct SampleContainer {
    const char *name;
    const char *image;
    const char *state;
    const char *status;
    const char *ports;
    const char *runningFor;
    const char *project;
    const char *service;
    const char *cpu;
    const char *mem;
    const char *memPerc;
};

const SampleContainer kContainers[] = {
    {"webshop-web-1", "nginx:1.27-alpine", "running", "Up 3 hours (healthy)", "0.0.0.0:8080->80/tcp, [::]:8080->80/tcp", "3 hours ago", "webshop", "web", "0.04%", "11.8MiB / 15.5GiB", "0.07%"},
    {"webshop-api-1", "python:3.12-slim", "running", "Up 3 hours", "0.0.0.0:8000->8000/tcp, [::]:8000->8000/tcp", "3 hours ago", "webshop", "api", "1.27%", "142.3MiB / 15.5GiB", "0.90%"},
    {"webshop-db-1", "postgres:16", "running", "Up 3 hours (healthy)", "5432/tcp", "3 hours ago", "webshop", "db", "0.31%", "61.4MiB / 15.5GiB", "0.39%"},
    {"webshop-cache-1", "redis:7-alpine", "running", "Up 3 hours", "6379/tcp", "3 hours ago", "webshop", "cache", "0.18%", "9.2MiB / 15.5GiB", "0.06%"},
    {"grafana", "grafana/grafana:11.2.0", "running", "Up 45 minutes", "0.0.0.0:3000->3000/tcp", "45 minutes ago", "", "", "0.52%", "88.6MiB / 15.5GiB", "0.56%"},
    {"adminer", "adminer:latest", "paused", "Up 2 hours (Paused)", "0.0.0.0:8081->8080/tcp", "2 hours ago", "", "", "", "", ""},
    {"rabbitmq", "rabbitmq:3-management", "exited", "Exited (0) 2 days ago", "", "6 days ago", "", "", "", "", ""},
    {"mailpit", "axllent/mailpit:latest", "created", "Created", "", "About a minute ago", "", "", "", "", ""},
};

struct SampleImage {
    const char *repository;
    const char *tag;
    const char *size;
    const char *since;
};

const SampleImage kImages[] = {
    {"nginx", "1.27-alpine", "47.9MB", "2 weeks ago"},
    {"python", "3.12-slim", "124MB", "3 weeks ago"},
    {"postgres", "16", "432MB", "4 weeks ago"},
    {"redis", "7-alpine", "41.2MB", "4 weeks ago"},
    {"grafana/grafana", "11.2.0", "469MB", "2 months ago"},
    {"adminer", "latest", "118MB", "5 weeks ago"},
    {"rabbitmq", "3-management", "251MB", "2 months ago"},
    {"axllent/mailpit", "latest", "31.5MB", "10 days ago"},
    {"node", "20-alpine", "135MB", "3 weeks ago"},
    {"<none>", "<none>", "1.08GB", "5 days ago"},
};

struct SampleVolume {
    const char *name;
};

const SampleVolume kVolumes[] = {
    {"webshop_pgdata"},
    {"webshop_redis"},
    {"grafana-storage"},
    {"rabbitmq-data"},
};

struct SampleNetwork {
    const char *name;
    const char *driver;
    const char *scope;
};

const SampleNetwork kNetworks[] = {
    {"bridge", "bridge", "local"},
    {"host", "host", "local"},
    {"none", "null", "local"},
    {"webshop_default", "bridge", "local"},
    {"monitoring", "bridge", "local"},
};

QByteArray line(const QJsonObject &obj)
{
    return QJsonDocument(obj).toJson(QJsonDocument::Compact) + '\n';
}

QString containerId(const SampleContainer &c)
{
    return fakeId(QString::fromLatin1(c.name));
}

QString imageId(const SampleImage &i)
{
    return QStringLiteral("sha256:") + fakeId(QString::fromLatin1(i.repository) + QLatin1Char(':') + QString::fromLatin1(i.tag) + QString::fromLatin1(i.since));
}

QString volumeName(const SampleVolume &v)
{
    return QString::fromLatin1(v.name);
}

QByteArray info()
{
    QJsonObject obj{
        {QStringLiteral("ServerVersion"), QStringLiteral("27.3.1")},
        {QStringLiteral("OperatingSystem"), QStringLiteral("Arch Linux")},
        {QStringLiteral("Driver"), QStringLiteral("overlay2")},
        {QStringLiteral("DockerRootDir"), QStringLiteral("/var/lib/docker")},
        {QStringLiteral("Containers"), int(std::size(kContainers))},
        {QStringLiteral("Images"), int(std::size(kImages))},
    };
    return line(obj);
}

QByteArray containers()
{
    QByteArray out;
    for (const auto &c : kContainers) {
        QString labels;
        if (*c.project) {
            labels = QStringLiteral("com.docker.compose.project=%1,com.docker.compose.service=%2,com.docker.compose.oneoff=False")
                         .arg(QString::fromLatin1(c.project), QString::fromLatin1(c.service));
        }
        out += line(QJsonObject{
            {QStringLiteral("ID"), containerId(c)},
            {QStringLiteral("Names"), QString::fromLatin1(c.name)},
            {QStringLiteral("Image"), QString::fromLatin1(c.image)},
            {QStringLiteral("State"), QString::fromLatin1(c.state)},
            {QStringLiteral("Status"), QString::fromLatin1(c.status)},
            {QStringLiteral("Ports"), QString::fromLatin1(c.ports)},
            {QStringLiteral("RunningFor"), QString::fromLatin1(c.runningFor)},
            {QStringLiteral("Labels"), labels},
        });
    }
    return out;
}

QByteArray stats()
{
    QByteArray out;
    for (const auto &c : kContainers) {
        if (qstrcmp(c.state, "running") != 0) {
            continue;
        }
        out += line(QJsonObject{
            {QStringLiteral("ID"), containerId(c)},
            {QStringLiteral("Name"), QString::fromLatin1(c.name)},
            {QStringLiteral("CPUPerc"), QString::fromLatin1(c.cpu)},
            {QStringLiteral("MemUsage"), QString::fromLatin1(c.mem)},
            {QStringLiteral("MemPerc"), QString::fromLatin1(c.memPerc)},
            {QStringLiteral("NetIO"), QStringLiteral("1.2MB / 845kB")},
            {QStringLiteral("BlockIO"), QStringLiteral("4.1MB / 0B")},
        });
    }
    return out;
}

QByteArray images()
{
    QByteArray out;
    for (const auto &i : kImages) {
        out += line(QJsonObject{
            {QStringLiteral("ID"), imageId(i)},
            {QStringLiteral("Repository"), QString::fromLatin1(i.repository)},
            {QStringLiteral("Tag"), QString::fromLatin1(i.tag)},
            {QStringLiteral("Size"), QString::fromLatin1(i.size)},
            {QStringLiteral("CreatedSince"), QString::fromLatin1(i.since)},
        });
    }
    return out;
}

QByteArray volumes()
{
    QByteArray out;
    for (const auto &v : kVolumes) {
        out += line(QJsonObject{
            {QStringLiteral("Name"), volumeName(v)},
            {QStringLiteral("Driver"), QStringLiteral("local")},
            {QStringLiteral("Scope"), QStringLiteral("local")},
            {QStringLiteral("Mountpoint"), QStringLiteral("/var/lib/docker/volumes/%1/_data").arg(volumeName(v))},
        });
    }
    return out;
}

QByteArray networks()
{
    QByteArray out;
    for (const auto &n : kNetworks) {
        out += line(QJsonObject{
            {QStringLiteral("ID"), fakeId(QString::fromLatin1(n.name))},
            {QStringLiteral("Name"), QString::fromLatin1(n.name)},
            {QStringLiteral("Driver"), QString::fromLatin1(n.driver)},
            {QStringLiteral("Scope"), QString::fromLatin1(n.scope)},
        });
    }
    return out;
}

QByteArray composeLs()
{
    // `docker compose ls --format json` prints a JSON array.
    QJsonArray array{
        QJsonObject{
            {QStringLiteral("Name"), QStringLiteral("webshop")},
            {QStringLiteral("Status"), QStringLiteral("running(4)")},
            {QStringLiteral("ConfigFiles"), QStringLiteral("/home/user/webshop/docker-compose.yml")},
        },
    };
    return QJsonDocument(array).toJson(QJsonDocument::Compact) + '\n';
}

QByteArray composeConfig()
{
    // Minimal merged config: the app only reads the top-level "name".
    const QJsonObject obj{
        {QStringLiteral("name"), QStringLiteral("sample-stack")},
        {QStringLiteral("services"),
         QJsonObject{{QStringLiteral("web"), QJsonObject{{QStringLiteral("image"), QStringLiteral("nginx:alpine")}}}}},
    };
    return QJsonDocument(obj).toJson(QJsonDocument::Indented);
}

QByteArray systemDf()
{
    const auto row = [](const char *type, int total, int active, const char *size, const char *reclaimable) {
        return line(QJsonObject{
            {QStringLiteral("Type"), QString::fromLatin1(type)},
            {QStringLiteral("TotalCount"), QString::number(total)},
            {QStringLiteral("Active"), QString::number(active)},
            {QStringLiteral("Size"), QString::fromLatin1(size)},
            {QStringLiteral("Reclaimable"), QString::fromLatin1(reclaimable)},
        });
    };
    return row("Images", int(std::size(kImages)), 8, "2.72GB", "1.21GB (44%)") + row("Containers", int(std::size(kContainers)), 6, "18.4MB", "1.6MB (8%)")
        + row("Local Volumes", int(std::size(kVolumes)), 4, "318.6MB", "0B (0%)") + row("Build Cache", 24, 0, "356.2MB", "356.2MB");
}

QByteArray inspect(const QString &target)
{
    for (const auto &c : kContainers) {
        if (target == containerId(c) || target == QLatin1String(c.name)) {
            const QJsonObject obj{
                {QStringLiteral("Id"), containerId(c)},
                {QStringLiteral("Name"), QLatin1Char('/') + QString::fromLatin1(c.name)},
                {QStringLiteral("State"), QJsonObject{{QStringLiteral("Status"), QString::fromLatin1(c.state)}}},
                {QStringLiteral("Config"),
                 QJsonObject{{QStringLiteral("Image"), QString::fromLatin1(c.image)}, {QStringLiteral("Env"), QJsonArray{QStringLiteral("TZ=UTC")}}}},
                {QStringLiteral("HostConfig"), QJsonObject{{QStringLiteral("RestartPolicy"), QJsonObject{{QStringLiteral("Name"), QStringLiteral("unless-stopped")}}}}},
            };
            return QJsonDocument(QJsonArray{obj}).toJson(QJsonDocument::Indented);
        }
    }
    for (const auto &i : kImages) {
        if (target == imageId(i)) {
            const QJsonObject obj{
                {QStringLiteral("Id"), imageId(i)},
                {QStringLiteral("RepoTags"), QJsonArray{QString::fromLatin1(i.repository) + QLatin1Char(':') + QString::fromLatin1(i.tag)}},
                {QStringLiteral("Architecture"), QStringLiteral("amd64")},
                {QStringLiteral("Os"), QStringLiteral("linux")},
            };
            return QJsonDocument(QJsonArray{obj}).toJson(QJsonDocument::Indented);
        }
    }
    for (const auto &v : kVolumes) {
        if (target == volumeName(v)) {
            const QJsonObject obj{
                {QStringLiteral("Name"), volumeName(v)},
                {QStringLiteral("Driver"), QStringLiteral("local")},
                {QStringLiteral("Mountpoint"), QStringLiteral("/var/lib/docker/volumes/%1/_data").arg(volumeName(v))},
                {QStringLiteral("Scope"), QStringLiteral("local")},
            };
            return QJsonDocument(QJsonArray{obj}).toJson(QJsonDocument::Indented);
        }
    }
    for (const auto &n : kNetworks) {
        if (target == fakeId(QString::fromLatin1(n.name)) || target == QLatin1String(n.name)) {
            const QJsonObject obj{
                {QStringLiteral("Id"), fakeId(QString::fromLatin1(n.name))},
                {QStringLiteral("Name"), QString::fromLatin1(n.name)},
                {QStringLiteral("Driver"), QString::fromLatin1(n.driver)},
                {QStringLiteral("Scope"), QString::fromLatin1(n.scope)},
            };
            return QJsonDocument(QJsonArray{obj}).toJson(QJsonDocument::Indented);
        }
    }
    return {};
}
}

Reply respond(const QStringList &args)
{
    const QString cmd = args.value(0);
    const QString sub = args.value(1);
    if (cmd == QLatin1String("info")) {
        return {0, info(), {}};
    }
    if (cmd == QLatin1String("ps")) {
        return {0, containers(), {}};
    }
    if (cmd == QLatin1String("stats")) {
        return {0, stats(), {}};
    }
    if (cmd == QLatin1String("images")) {
        return {0, images(), {}};
    }
    if (cmd == QLatin1String("volume") && sub == QLatin1String("ls")) {
        return {0, volumes(), {}};
    }
    if (cmd == QLatin1String("network") && sub == QLatin1String("ls")) {
        return {0, networks(), {}};
    }
    if (cmd == QLatin1String("system") && sub == QLatin1String("df")) {
        return {0, systemDf(), {}};
    }
    if (cmd == QLatin1String("compose")) {
        if (args.contains(QLatin1String("ls"))) {
            return {0, composeLs(), {}};
        }
        if (args.contains(QLatin1String("config"))) {
            return {0, composeConfig(), {}};
        }
        // up, down, pull, stop, start, restart... "succeed" without changing anything.
        return {0, {}, {}};
    }
    if (cmd == QLatin1String("inspect")) {
        const QByteArray out = inspect(args.value(1));
        if (out.isEmpty()) {
            return {1, {}, QByteArrayLiteral("Error: No such object: ") + args.value(1).toUtf8() + '\n'};
        }
        return {0, out, {}};
    }
    // Actions (start, stop, rm, run, prune...) "succeed" without changing anything.
    return {0, {}, {}};
}

QString logs(const QString &containerName)
{
    QStringList lines;
    if (containerName.contains(QLatin1String("web"))) {
        lines = {
            QStringLiteral("/docker-entrypoint.sh: Configuration complete; ready for start up"),
            QStringLiteral("2026/12/05 09:12:01 [notice] 1#1: nginx/1.27.3"),
            QStringLiteral("2026/12/05 09:12:01 [notice] 1#1: start worker processes"),
        };
        const char *paths[] = {"/", "/static/app.css", "/static/app.js", "/api/products?page=1", "/api/cart", "/favicon.ico", "/api/products?page=2", "/healthz"};
        int minute = 14;
        int second = 3;
        for (int round = 0; round < 3; ++round) {
            for (const char *path : paths) {
                second += 7;
                if (second >= 60) {
                    second -= 60;
                    ++minute;
                }
                lines << QStringLiteral("172.18.0.1 - - [05/Dec/2026:09:%1:%2 +0000] \"GET %3 HTTP/1.1\" 200 %4 \"-\" \"Mozilla/5.0 (X11; Linux x86_64)\"")
                             .arg(minute, 2, 10, QLatin1Char('0'))
                             .arg(second, 2, 10, QLatin1Char('0'))
                             .arg(QString::fromLatin1(path))
                             .arg(512 + 97 * (second + minute));
            }
        }
    } else {
        lines = {
            QStringLiteral("Starting %1...").arg(containerName),
            QStringLiteral("Ready to accept connections"),
        };
    }
    return lines.join(QLatin1Char('\n')) + QLatin1Char('\n');
}

QString pullOutput(const QString &image)
{
    const QString tag = image.contains(QLatin1Char(':')) ? image.section(QLatin1Char(':'), -1) : QStringLiteral("latest");
    return QStringLiteral("%1: Pulling from library/%2\n"
                          "Digest: sha256:%3\n"
                          "Status: Downloaded newer image for %4\n")
        .arg(tag, image.section(QLatin1Char(':'), 0, 0), fakeId(image), image);
}

QString logsTargetId()
{
    return containerId(kContainers[0]);
}

QString logsTargetName()
{
    return QString::fromLatin1(kContainers[0].name);
}
}
