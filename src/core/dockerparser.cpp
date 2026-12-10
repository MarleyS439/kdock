// SPDX-License-Identifier: LicenseRef-KDock-Proprietary
#include "dockerparser.h"

#include <KLocalizedString>

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QVariantMap>

namespace DockerParser
{
namespace
{
QList<QJsonObject> jsonObjects(const QByteArray &jsonLines)
{
    QList<QJsonObject> objects;
    const auto lines = jsonLines.split('\n');
    for (const auto &line : lines) {
        const auto trimmed = line.trimmed();
        if (trimmed.isEmpty()) {
            continue;
        }
        const auto doc = QJsonDocument::fromJson(trimmed);
        if (doc.isObject()) {
            objects.append(doc.object());
        }
    }
    return objects;
}

QString str(const QJsonObject &obj, const char *key)
{
    const auto value = obj.value(QLatin1String(key));
    if (value.isDouble()) {
        return QString::number(value.toInteger());
    }
    return value.toString();
}

QStringList splitList(const QString &text)
{
    static const QRegularExpression separators(QStringLiteral("[,\\n]+"));
    QStringList result;
    const auto parts = text.split(separators, Qt::SkipEmptyParts);
    for (const auto &part : parts) {
        const QString trimmed = part.trimmed();
        if (!trimmed.isEmpty()) {
            result.append(trimmed);
        }
    }
    return result;
}

QString stripDaemonPrefix(QString message)
{
    static const QString prefix = QStringLiteral("Error response from daemon: ");
    if (message.startsWith(prefix)) {
        message.remove(0, prefix.size());
    }
    return message;
}

bool isPermissionError(const QString &text)
{
    return text.contains(QLatin1String("permission denied"), Qt::CaseInsensitive)
        && (text.contains(QLatin1String("docker.sock")) || text.contains(QLatin1String("daemon socket"))
            || text.contains(QLatin1String("docker API"), Qt::CaseInsensitive));
}
}

QString firstNonEmptyLine(const QByteArray &data)
{
    const auto lines = QString::fromUtf8(data).split(QLatin1Char('\n'), Qt::SkipEmptyParts);
    for (const auto &line : lines) {
        const QString trimmed = line.trimmed();
        if (!trimmed.isEmpty()) {
            return trimmed;
        }
    }
    return {};
}

EngineInfo parseInfo(const QByteArray &json)
{
    const auto obj = QJsonDocument::fromJson(json.trimmed()).object();
    EngineInfo info;
    info.serverVersion = str(obj, "ServerVersion");
    info.operatingSystem = str(obj, "OperatingSystem");
    info.storageDriver = str(obj, "Driver");
    info.rootDir = str(obj, "DockerRootDir");
    return info;
}

QVector<ContainerItem> parseContainers(const QByteArray &jsonLines)
{
    QVector<ContainerItem> list;
    for (const auto &obj : jsonObjects(jsonLines)) {
        ContainerItem item;
        item.id = str(obj, "ID");
        item.shortId = item.id.left(12);
        item.name = str(obj, "Names").section(QLatin1Char(','), 0, 0);
        if (item.name.startsWith(QLatin1Char('/'))) {
            item.name.remove(0, 1);
        }
        item.image = str(obj, "Image");
        item.state = str(obj, "State").toLower();
        item.status = humanStatus(str(obj, "Status"));
        item.ports = str(obj, "Ports");
        item.createdAt = str(obj, "RunningFor");
        item.primaryHttpPort = extractFirstHttpPort(item.ports);

        const auto labelParts = str(obj, "Labels").split(QLatin1Char(','), Qt::SkipEmptyParts);
        for (const auto &part : labelParts) {
            if (part.startsWith(QLatin1String("com.docker.compose.project="))) {
                item.composeProject = part.section(QLatin1Char('='), 1);
            } else if (part.startsWith(QLatin1String("com.docker.compose.service="))) {
                item.composeService = part.section(QLatin1Char('='), 1);
            }
        }
        list.append(item);
    }
    return list;
}

QVector<ContainerStats> parseStats(const QByteArray &jsonLines)
{
    QVector<ContainerStats> stats;
    for (const auto &obj : jsonObjects(jsonLines)) {
        ContainerStats s;
        s.id = str(obj, "ID");
        s.cpuPerc = str(obj, "CPUPerc");
        s.memUsage = str(obj, "MemUsage");
        s.memPerc = str(obj, "MemPerc");
        s.netIO = str(obj, "NetIO");
        s.blockIO = str(obj, "BlockIO");
        stats.append(s);
    }
    return stats;
}

QVector<ImageItem> parseImages(const QByteArray &jsonLines)
{
    QVector<ImageItem> list;
    for (const auto &obj : jsonObjects(jsonLines)) {
        ImageItem item;
        item.id = str(obj, "ID");
        QString cleanId = item.id;
        if (cleanId.startsWith(QLatin1String("sha256:"))) {
            cleanId.remove(0, 7);
        }
        item.shortId = cleanId.left(12);
        item.repository = str(obj, "Repository");
        item.tag = str(obj, "Tag");
        item.size = str(obj, "Size");
        item.createdSince = humanSince(str(obj, "CreatedSince"));
        list.append(item);
    }
    return list;
}

QVector<ResourceItem> parseVolumes(const QByteArray &jsonLines)
{
    QVector<ResourceItem> list;
    for (const auto &obj : jsonObjects(jsonLines)) {
        ResourceItem item;
        item.id = str(obj, "Name");
        item.name = item.id;
        item.driver = str(obj, "Driver");
        item.scope = str(obj, "Scope");
        item.detail = str(obj, "Mountpoint");
        list.append(item);
    }
    return list;
}

QVector<ResourceItem> parseNetworks(const QByteArray &jsonLines)
{
    QVector<ResourceItem> list;
    for (const auto &obj : jsonObjects(jsonLines)) {
        ResourceItem item;
        item.id = str(obj, "ID");
        item.name = str(obj, "Name");
        item.driver = str(obj, "Driver");
        item.scope = str(obj, "Scope");
        item.detail = item.id.left(12);
        item.builtIn = (item.name == QLatin1String("bridge") || item.name == QLatin1String("host") || item.name == QLatin1String("none"));
        list.append(item);
    }
    return list;
}

QVariantList parseSystemDf(const QByteArray &jsonLines)
{
    QVariantList items;
    for (const auto &obj : jsonObjects(jsonLines)) {
        QVariantMap map;
        map.insert(QStringLiteral("type"), diskUsageTypeLabel(str(obj, "Type")));
        map.insert(QStringLiteral("totalCount"), str(obj, "TotalCount"));
        map.insert(QStringLiteral("active"), str(obj, "Active"));
        map.insert(QStringLiteral("size"), str(obj, "Size"));
        map.insert(QStringLiteral("reclaimable"), str(obj, "Reclaimable"));
        items.append(map);
    }
    return items;
}

QVector<ComposeProjectInfo> parseComposeProjects(const QByteArray &json)
{
    QVector<ComposeProjectInfo> list;
    const auto doc = QJsonDocument::fromJson(json.trimmed());
    QJsonArray array;
    if (doc.isArray()) {
        array = doc.array();
    } else if (doc.isObject()) {
        // Tolerate a single object, just in case.
        array.append(doc.object());
    }
    for (const auto &value : array) {
        if (!value.isObject()) {
            continue;
        }
        const auto obj = value.toObject();
        ComposeProjectInfo project;
        project.name = str(obj, "Name");
        project.status = str(obj, "Status");
        project.configFiles = str(obj, "ConfigFiles");
        if (!project.name.isEmpty()) {
            list.append(project);
        }
    }
    return list;
}

ComposeCounts parseComposeStatusCounts(const QString &status)
{
    ComposeCounts counts;
    static const QRegularExpression re(QStringLiteral("([A-Za-z]+)\\((\\d+)\\)"));
    auto it = re.globalMatch(status);
    while (it.hasNext()) {
        const auto match = it.next();
        const int n = match.captured(2).toInt();
        counts.total += n;
        if (match.captured(1).compare(QLatin1String("running"), Qt::CaseInsensitive) == 0) {
            counts.running += n;
        }
    }
    return counts;
}

int extractFirstHttpPort(const QString &portsText)
{
    static const QRegularExpression re(QStringLiteral("(?:0\\.0\\.0\\.0|127\\.0\\.0\\.1|\\[::\\]|\\[::1\\]):(\\d+)->"));
    const auto match = re.match(portsText);
    return match.hasMatch() ? match.captured(1).toInt() : 0;
}

QStringList buildRunArgs(const RunOptions &options)
{
    QStringList args{QStringLiteral("run"), QStringLiteral("-d")};
    const QString name = options.name.trimmed();
    if (!name.isEmpty()) {
        args << QStringLiteral("--name") << name;
    }
    if (options.autoRemove) {
        args << QStringLiteral("--rm");
    } else if (!options.restartPolicy.isEmpty() && options.restartPolicy != QLatin1String("no")) {
        args << QStringLiteral("--restart") << options.restartPolicy;
    }
    for (const auto &p : splitList(options.ports)) {
        args << QStringLiteral("-p") << p;
    }
    for (const auto &e : splitList(options.envVars)) {
        args << QStringLiteral("-e") << e;
    }
    for (const auto &v : splitList(options.volumes)) {
        args << QStringLiteral("-v") << v;
    }
    // "--" keeps an image name that starts with "-" from being read as an option.
    args << QStringLiteral("--") << options.image.trimmed();
    return args;
}

QString humanDuration(const QString &dockerDuration)
{
    // Formats produced by go-units HumanDuration, used by the Docker CLI.
    const QString d = dockerDuration.trimmed();
    if (d.compare(QLatin1String("Less than a second"), Qt::CaseInsensitive) == 0) {
        return i18nc("duration", "less than a second");
    }
    if (d.compare(QLatin1String("About a minute"), Qt::CaseInsensitive) == 0) {
        return i18nc("duration", "about a minute");
    }
    if (d.compare(QLatin1String("About an hour"), Qt::CaseInsensitive) == 0) {
        return i18nc("duration", "about an hour");
    }
    static const QRegularExpression re(QStringLiteral("^(\\d+) (second|minute|hour|day|week|month|year)s?$"), QRegularExpression::CaseInsensitiveOption);
    const auto m = re.match(d);
    if (!m.hasMatch()) {
        return dockerDuration;
    }
    const int n = m.captured(1).toInt();
    const QString unit = m.captured(2).toLower();
    if (unit == QLatin1String("second")) {
        return i18ncp("duration", "1 second", "%1 seconds", n);
    }
    if (unit == QLatin1String("minute")) {
        return i18ncp("duration", "1 minute", "%1 minutes", n);
    }
    if (unit == QLatin1String("hour")) {
        return i18ncp("duration", "1 hour", "%1 hours", n);
    }
    if (unit == QLatin1String("day")) {
        return i18ncp("duration", "1 day", "%1 days", n);
    }
    if (unit == QLatin1String("week")) {
        return i18ncp("duration", "1 week", "%1 weeks", n);
    }
    if (unit == QLatin1String("month")) {
        return i18ncp("duration", "1 month", "%1 months", n);
    }
    return i18ncp("duration", "1 year", "%1 years", n);
}

QString humanSince(const QString &dockerSince)
{
    const QString s = dockerSince.trimmed();
    static const QRegularExpression re(QStringLiteral("^(.+) ago$"));
    const auto m = re.match(s);
    if (!m.hasMatch()) {
        return dockerSince;
    }
    return i18nc("relative time in the past; %1 is a duration such as '3 days'", "%1 ago", humanDuration(m.captured(1)));
}

QString humanStatus(const QString &dockerStatus)
{
    const QString s = dockerStatus.trimmed();
    static const QRegularExpression upRe(QStringLiteral("^Up (.+?)(?: \\((healthy|unhealthy|health: starting|Paused)\\))?$"));
    static const QRegularExpression exitedRe(QStringLiteral("^Exited \\((-?\\d+)\\) (.+) ago$"));
    static const QRegularExpression restartingRe(QStringLiteral("^Restarting \\((-?\\d+)\\) (.+) ago$"));

    if (const auto m = upRe.match(s); m.hasMatch()) {
        const QString duration = humanDuration(m.captured(1));
        const QString extra = m.captured(2);
        if (extra == QLatin1String("healthy")) {
            return i18nc("container status; %1 is a duration", "Up %1 (healthy)", duration);
        }
        if (extra == QLatin1String("unhealthy")) {
            return i18nc("container status; %1 is a duration", "Up %1 (unhealthy)", duration);
        }
        if (extra == QLatin1String("health: starting")) {
            return i18nc("container status; %1 is a duration", "Up %1 (health check starting)", duration);
        }
        if (extra == QLatin1String("Paused")) {
            return i18nc("container status; %1 is a duration", "Paused (up %1)", duration);
        }
        return i18nc("container status; %1 is a duration", "Up %1", duration);
    }
    if (const auto m = exitedRe.match(s); m.hasMatch()) {
        return i18nc("container status; %1 is the exit code, %2 a duration", "Exited with code %1, %2 ago", m.captured(1), humanDuration(m.captured(2)));
    }
    if (const auto m = restartingRe.match(s); m.hasMatch()) {
        return i18nc("container status; %1 is the exit code, %2 a duration", "Restarting (exit code %1, %2 ago)", m.captured(1), humanDuration(m.captured(2)));
    }
    if (s == QLatin1String("Created")) {
        return i18nc("container status", "Created, never started");
    }
    if (s == QLatin1String("Removal In Progress")) {
        return i18nc("container status", "Removal in progress");
    }
    if (s == QLatin1String("Dead")) {
        return i18nc("container status", "Dead");
    }
    return dockerStatus;
}

QString diskUsageTypeLabel(const QString &dockerType)
{
    if (dockerType == QLatin1String("Images")) {
        return i18nc("docker disk usage type", "Images");
    }
    if (dockerType == QLatin1String("Containers")) {
        return i18nc("docker disk usage type", "Containers");
    }
    if (dockerType == QLatin1String("Local Volumes")) {
        return i18nc("docker disk usage type", "Local volumes");
    }
    if (dockerType == QLatin1String("Build Cache")) {
        return i18nc("docker disk usage type", "Build cache");
    }
    return dockerType;
}

QString describeDaemonError(int exitCode, const QByteArray &stdErr)
{
    if (exitCode == -1) {
        return i18n("The \"docker\" command was not found. Install Docker to use KDock.");
    }
    const QString text = QString::fromUtf8(stdErr);
    if (isPermissionError(text)) {
        return i18n("Permission denied while connecting to the Docker socket. Add your user to the \"docker\" group and log in again, or use rootless Docker.");
    }
    if (text.contains(QLatin1String("Cannot connect to the Docker daemon"), Qt::CaseInsensitive)
        || text.contains(QLatin1String("Is the docker daemon running"), Qt::CaseInsensitive)
        || text.contains(QLatin1String("failed to connect to the docker API"), Qt::CaseInsensitive)) {
        return i18n("Cannot connect to the Docker daemon. Start the Docker service and try again.");
    }
    const QString line = stripDaemonPrefix(firstNonEmptyLine(stdErr));
    if (line.isEmpty()) {
        return i18n("Docker daemon is not running.");
    }
    return i18nc("%1 is an untranslated message from Docker", "Docker reported: %1", line);
}

QString describeCommandError(const QString &failure, int exitCode, const QByteArray &stdErr)
{
    QString reason;
    if (exitCode == -1) {
        reason = i18n("the \"docker\" command was not found");
    } else if (isPermissionError(QString::fromUtf8(stdErr))) {
        reason = i18n("permission denied on the Docker socket");
    } else {
        reason = stripDaemonPrefix(firstNonEmptyLine(stdErr));
    }
    if (reason.isEmpty()) {
        return failure;
    }
    return i18nc("%1 says what failed, %2 is the reason (often an untranslated message from Docker)", "%1: %2", failure, reason);
}
}
