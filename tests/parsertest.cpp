// SPDX-License-Identifier: LicenseRef-KDock-Proprietary
#include "containermodel.h"
#include "dockerclient.h"
#include "dockerparser.h"
#include "imagemodel.h"
#include "resourcemodel.h"
#include "sampledata.h"

#include <KLocalizedString>
#include <QSignalSpy>
#include <QtTest>

using namespace DockerParser;

class ParserTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase()
    {
        KLocalizedString::setApplicationDomain("kdock");
    }

    void parsesContainers()
    {
        const QByteArray out =
            R"json({"ID":"0123456789abcdef0123","Names":"/shop-web-1","Image":"nginx:alpine","State":"running","Status":"Up 3 hours (healthy)","Ports":"0.0.0.0:8080->80/tcp, [::]:8080->80/tcp","RunningFor":"3 hours ago","Labels":"com.docker.compose.project=shop,com.docker.compose.service=web"})json"
            "\n\n"
            R"json({"ID":"fedcba9876543210fedc","Names":"db","Image":"postgres:16","State":"exited","Status":"Exited (137) 2 days ago","Ports":"","Labels":""})json"
            "\nnot json\n";
        const auto list = parseContainers(out);
        QCOMPARE(list.size(), 2);
        QCOMPARE(list[0].name, QStringLiteral("shop-web-1"));
        QCOMPARE(list[0].shortId, QStringLiteral("0123456789ab"));
        QCOMPARE(list[0].composeProject, QStringLiteral("shop"));
        QCOMPARE(list[0].composeService, QStringLiteral("web"));
        QCOMPARE(list[0].primaryHttpPort, 8080);
        QCOMPARE(list[0].status, QStringLiteral("Up 3 hours (healthy)"));
        QCOMPARE(list[1].state, QStringLiteral("exited"));
        QCOMPARE(list[1].status, QStringLiteral("Exited with code 137, 2 days ago"));
        QCOMPARE(list[1].primaryHttpPort, 0);
        QVERIFY(list[1].composeProject.isEmpty());
    }

    void parsesComposeProjects()
    {
        const QByteArray out =
            R"json([{"Name":"webshop","Status":"running(4)","ConfigFiles":"/home/me/webshop/docker-compose.yml"},)json"
            R"json({"Name":"blog","Status":"running(1), exited(2)","ConfigFiles":"/srv/blog/compose.yaml"}])json";
        const auto list = parseComposeProjects(out);
        QCOMPARE(list.size(), 2);
        QCOMPARE(list[0].name, QStringLiteral("webshop"));
        QCOMPARE(list[0].status, QStringLiteral("running(4)"));
        QCOMPARE(list[0].configFiles, QStringLiteral("/home/me/webshop/docker-compose.yml"));
        QCOMPARE(list[1].name, QStringLiteral("blog"));
    }

    void parsesEmptyComposeProjects()
    {
        QCOMPARE(parseComposeProjects(QByteArray()).size(), 0);
        QCOMPARE(parseComposeProjects(QByteArrayLiteral("[]")).size(), 0);
        QCOMPARE(parseComposeProjects(QByteArrayLiteral("not json")).size(), 0);
    }

    void parsesComposeStatusCounts_data()
    {
        QTest::addColumn<QString>("status");
        QTest::addColumn<int>("running");
        QTest::addColumn<int>("total");
        QTest::newRow("all running") << QStringLiteral("running(4)") << 4 << 4;
        QTest::newRow("mixed") << QStringLiteral("running(1), exited(2)") << 1 << 3;
        QTest::newRow("none running") << QStringLiteral("exited(3)") << 0 << 3;
        QTest::newRow("empty") << QString() << 0 << 0;
    }

    void parsesComposeStatusCounts()
    {
        QFETCH(QString, status);
        QFETCH(int, running);
        QFETCH(int, total);
        const auto counts = parseComposeStatusCounts(status);
        QCOMPARE(counts.running, running);
        QCOMPARE(counts.total, total);
    }

    void extractsHttpPort_data()
    {
        QTest::addColumn<QString>("ports");
        QTest::addColumn<int>("port");
        QTest::newRow("all interfaces") << QStringLiteral("0.0.0.0:3000->3000/tcp") << 3000;
        QTest::newRow("ipv6") << QStringLiteral("[::]:8443->443/tcp") << 8443;
        QTest::newRow("loopback") << QStringLiteral("127.0.0.1:5000->5000/tcp") << 5000;
        QTest::newRow("not published") << QStringLiteral("5432/tcp") << 0;
        QTest::newRow("other interface") << QStringLiteral("192.0.2.10:80->80/tcp") << 0;
        QTest::newRow("empty") << QString() << 0;
    }

    void extractsHttpPort()
    {
        QFETCH(QString, ports);
        QFETCH(int, port);
        QCOMPARE(extractFirstHttpPort(ports), port);
    }

    void parsesImagesVolumesNetworks()
    {
        const auto images = parseImages(R"json({"ID":"sha256:abcdef0123456789abcdef","Repository":"redis","Tag":"7","Size":"41MB","CreatedSince":"About an hour ago"})json");
        QCOMPARE(images.size(), 1);
        QCOMPARE(images[0].shortId, QStringLiteral("abcdef012345"));
        QCOMPARE(images[0].createdSince, QStringLiteral("about an hour ago"));

        const auto volumes = parseVolumes(R"json({"Name":"pgdata","Driver":"local","Scope":"local","Mountpoint":"/var/lib/docker/volumes/pgdata/_data"})json");
        QCOMPARE(volumes.size(), 1);
        QCOMPARE(volumes[0].id, QStringLiteral("pgdata"));
        QCOMPARE(volumes[0].detail, QStringLiteral("/var/lib/docker/volumes/pgdata/_data"));

        const auto networks = parseNetworks(
            "{\"ID\":\"1111111111111111\",\"Name\":\"bridge\",\"Driver\":\"bridge\",\"Scope\":\"local\"}\n"
            "{\"ID\":\"2222222222222222\",\"Name\":\"app_default\",\"Driver\":\"bridge\",\"Scope\":\"local\"}\n");
        QCOMPARE(networks.size(), 2);
        QVERIFY(networks[0].builtIn);
        QVERIFY(!networks[1].builtIn);
        QCOMPARE(networks[1].detail, QStringLiteral("222222222222"));

        const auto df = parseSystemDf(R"json({"Type":"Build Cache","TotalCount":"3","Active":"0","Size":"10MB","Reclaimable":"10MB"})json");
        QCOMPARE(df.size(), 1);
        QCOMPARE(df[0].toMap().value(QStringLiteral("type")).toString(), QStringLiteral("Build cache"));

        const auto info = parseInfo(R"json({"ServerVersion":"27.0.0","OperatingSystem":"Test OS","Driver":"overlay2","DockerRootDir":"/var/lib/docker"})json");
        QCOMPARE(info.serverVersion, QStringLiteral("27.0.0"));
        QCOMPARE(info.storageDriver, QStringLiteral("overlay2"));
    }

    void humanizesDockerTexts_data()
    {
        QTest::addColumn<QString>("input");
        QTest::addColumn<QString>("expected");
        QTest::newRow("up") << QStringLiteral("Up 5 minutes") << QStringLiteral("Up 5 minutes");
        QTest::newRow("up about") << QStringLiteral("Up About an hour (unhealthy)") << QStringLiteral("Up about an hour (unhealthy)");
        QTest::newRow("paused") << QStringLiteral("Up 2 hours (Paused)") << QStringLiteral("Paused (up 2 hours)");
        QTest::newRow("starting") << QStringLiteral("Up Less than a second (health: starting)") << QStringLiteral("Up less than a second (health check starting)");
        QTest::newRow("singular") << QStringLiteral("Up 1 second") << QStringLiteral("Up 1 second");
        QTest::newRow("restarting") << QStringLiteral("Restarting (1) 3 seconds ago") << QStringLiteral("Restarting (exit code 1, 3 seconds ago)");
        QTest::newRow("created") << QStringLiteral("Created") << QStringLiteral("Created, never started");
        QTest::newRow("unknown") << QStringLiteral("Something new") << QStringLiteral("Something new");
    }

    void humanizesDockerTexts()
    {
        QFETCH(QString, input);
        QFETCH(QString, expected);
        QCOMPARE(humanStatus(input), expected);
    }

    void humanizesSince()
    {
        QCOMPARE(humanSince(QStringLiteral("3 weeks ago")), QStringLiteral("3 weeks ago"));
        QCOMPARE(humanSince(QStringLiteral("1 year ago")), QStringLiteral("1 year ago"));
        QCOMPARE(humanSince(QStringLiteral("N/A")), QStringLiteral("N/A"));
    }

    void buildsRunArguments()
    {
        RunOptions o;
        o.image = QStringLiteral(" nginx:alpine ");
        o.name = QStringLiteral("web");
        o.ports = QStringLiteral("8080:80, 8443:443");
        o.envVars = QStringLiteral("A=1\nB=two words");
        o.volumes = QStringLiteral("data:/data");
        o.restartPolicy = QStringLiteral("unless-stopped");
        QCOMPARE(buildRunArgs(o),
                 QStringList({QStringLiteral("run"), QStringLiteral("-d"), QStringLiteral("--name"), QStringLiteral("web"), QStringLiteral("--restart"),
                              QStringLiteral("unless-stopped"), QStringLiteral("-p"), QStringLiteral("8080:80"), QStringLiteral("-p"), QStringLiteral("8443:443"),
                              QStringLiteral("-e"), QStringLiteral("A=1"), QStringLiteral("-e"), QStringLiteral("B=two words"), QStringLiteral("-v"),
                              QStringLiteral("data:/data"), QStringLiteral("--"), QStringLiteral("nginx:alpine")}));

        RunOptions rm;
        rm.image = QStringLiteral("alpine");
        rm.restartPolicy = QStringLiteral("always");
        rm.autoRemove = true;
        const QStringList args = buildRunArgs(rm);
        QVERIFY(args.contains(QStringLiteral("--rm")));
        QVERIFY(!args.contains(QStringLiteral("--restart")));
        QCOMPARE(args.last(), QStringLiteral("alpine"));
    }

    void explainsErrors()
    {
        QVERIFY(describeDaemonError(-1, {}).contains(QStringLiteral("not found")));
        QVERIFY(describeDaemonError(1,
                                    "permission denied while trying to connect to the Docker daemon socket at unix:///var/run/docker.sock: "
                                    "Get \"http://%2Fvar%2Frun%2Fdocker.sock/v1.47/info\": dial unix /var/run/docker.sock: connect: permission denied")
                    .contains(QStringLiteral("\"docker\" group")));
        QVERIFY(describeDaemonError(1, "failed to connect to the docker API at unix:///var/run/docker.sock; check if the path is correct")
                    .startsWith(QStringLiteral("Cannot connect")));
        QCOMPARE(describeCommandError(QStringLiteral("Could not stop web"), 1, "Error response from daemon: No such container: web\n"),
                 QStringLiteral("Could not stop web: No such container: web"));
        QCOMPARE(describeCommandError(QStringLiteral("Could not stop web"), 1, {}), QStringLiteral("Could not stop web"));
    }

    void modelsExposeRolesAndKeepStats()
    {
        ContainerModel model;
        ContainerItem item;
        item.id = QStringLiteral("abc");
        item.name = QStringLiteral("web");
        item.state = QStringLiteral("running");
        model.setContainers({item});
        QCOMPARE(model.rowCount(), 1);
        QCOMPARE(model.roleNames().value(ContainerModel::NameRole), QByteArray("name"));

        ContainerStats stats;
        stats.id = item.id;
        stats.cpuPerc = QStringLiteral("1.5%");
        QSignalSpy changed(&model, &QAbstractItemModel::dataChanged);
        model.updateStats({stats});
        QCOMPARE(changed.count(), 1);
        QCOMPARE(model.data(model.index(0), ContainerModel::CpuPercRole).toString(), QStringLiteral("1.5%"));

        // A refresh keeps the last stats until new ones arrive.
        model.setContainers({item});
        QCOMPARE(model.data(model.index(0), ContainerModel::CpuPercRole).toString(), QStringLiteral("1.5%"));
        QVERIFY(!model.data(model.index(5), ContainerModel::NameRole).isValid());

        ImageModel images;
        images.setImages({ImageItem{QStringLiteral("sha256:1"), QStringLiteral("1"), QStringLiteral("redis"), QStringLiteral("7"), QStringLiteral("1MB"), QString()}});
        QCOMPARE(images.count(), 1);
        QCOMPARE(images.data(images.index(0), ImageModel::RepositoryRole).toString(), QStringLiteral("redis"));

        ResourceModel resources;
        ResourceItem net;
        net.name = QStringLiteral("host");
        net.builtIn = true;
        resources.setItems({net});
        QVERIFY(resources.data(resources.index(0), ResourceModel::BuiltInRole).toBool());
    }

    void sampleDataGoesThroughTheParsers()
    {
        const auto containers = parseContainers(SampleData::respond({QStringLiteral("ps")}).stdOut);
        QVERIFY(containers.size() >= 6);
        const auto images = parseImages(SampleData::respond({QStringLiteral("images")}).stdOut);
        QVERIFY(images.size() >= 6);
        QCOMPARE(parseVolumes(SampleData::respond({QStringLiteral("volume"), QStringLiteral("ls")}).stdOut).size(), 4);
        QCOMPARE(parseNetworks(SampleData::respond({QStringLiteral("network"), QStringLiteral("ls")}).stdOut).size(), 5);
        QCOMPARE(parseSystemDf(SampleData::respond({QStringLiteral("system"), QStringLiteral("df")}).stdOut).size(), 4);
        QCOMPARE(SampleData::respond({QStringLiteral("inspect"), QStringLiteral("nothing")}).exitCode, 1);
        QCOMPARE(SampleData::respond({QStringLiteral("inspect"), SampleData::logsTargetId()}).exitCode, 0);
    }

    void clientInSampleModeNeverNeedsDocker()
    {
        DockerClient client(true);
        QTRY_VERIFY(client.daemonRunning());
        QTRY_COMPARE(client.totalContainers(), 8);
        QTRY_VERIFY(client.imageCount() > 0);
        QTRY_COMPARE(client.volumeCount(), 4);
        QTRY_COMPARE(client.networkCount(), 5);
        QCOMPARE(client.runningCount() + client.pausedCount() + client.stoppedCount(), client.totalContainers());

        QSignalSpy toasts(&client, &DockerClient::toastRequested);
        client.stopContainer(SampleData::logsTargetId(), SampleData::logsTargetName());
        QTRY_COMPARE(toasts.count(), 1);
        QVERIFY(toasts.first().at(0).toString().contains(QStringLiteral("sample data")));
        QTRY_COMPARE(client.runningCount(), 5); // unchanged

        client.openLogs(SampleData::logsTargetId(), SampleData::logsTargetName());
        QVERIFY(client.logsText().contains(QStringLiteral("GET /")));
    }
};

QTEST_GUILESS_MAIN(ParserTest)
#include "parsertest.moc"
