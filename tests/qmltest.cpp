// SPDX-License-Identifier: LicenseRef-KDock-Proprietary
// Loads the real QML interface with the sample data and fails on any QML
// warning (unknown property, type error, broken binding...).
#include "dockerclient.h"
#include "sampledata.h"

#include <KLocalizedQmlContext>
#include <KLocalizedString>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QtTest>

class QmlTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void everyPageLoadsWithoutWarnings()
    {
        KLocalizedString::setApplicationDomain("kdock");
        QQuickStyle::setStyle(QStringLiteral("org.kde.desktop"));

        DockerClient client(true);
        QTRY_VERIFY(client.daemonRunning());
        QTRY_COMPARE(client.totalContainers(), 8);

        QQmlApplicationEngine engine;
        QStringList warnings;
        connect(&engine, &QQmlEngine::warnings, this, [&warnings](const QList<QQmlError> &list) {
            for (const auto &e : list) {
                // Kirigami's PageRow creates pages without a parent and reparents them;
                // Qt only reports this when the QML is loaded from files, as here.
                if (e.description().contains(QLatin1String("Created graphical object was not placed in the graphics scene"))) {
                    continue;
                }
                warnings << e.toString();
            }
        });
        KLocalization::setupLocalizedContext(&engine);
        engine.rootContext()->setContextProperty(QStringLiteral("dockerClient"), &client);
        engine.load(QUrl::fromLocalFile(QStringLiteral(KDOCK_SOURCE_DIR "/src/app/qml/Main.qml")));
        QVERIFY2(!engine.rootObjects().isEmpty(), qPrintable(warnings.join(QLatin1Char('\n'))));

        auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().first());
        QVERIFY(window);
        window->resize(1152, 720);

        const QStringList sections = {QStringLiteral("containers"), QStringLiteral("compose"), QStringLiteral("images"),
                                      QStringLiteral("volumes"), QStringLiteral("networks"), QStringLiteral("system")};
        for (int i = 0; i < sections.size(); ++i) {
            QVERIFY(QMetaObject::invokeMethod(window, "openSection", Q_ARG(QVariant, sections[i])));
            QTest::qWait(150);
            QCOMPARE(window->property("currentSection").toInt(), i);
        }

        QVERIFY(QMetaObject::invokeMethod(window, "openRunDialog", Q_ARG(QVariant, QStringLiteral("nginx:alpine"))));
        QTest::qWait(150);
        QVERIFY(QMetaObject::invokeMethod(window,
                                          "openLogsFor",
                                          Q_ARG(QVariant, SampleData::logsTargetId()),
                                          Q_ARG(QVariant, SampleData::logsTargetName())));
        QTest::qWait(300);
        QVERIFY(client.logsContainerName() == SampleData::logsTargetName());

        // The sample host reports one Compose project (webshop).
        QTRY_COMPARE(client.composeProjectCount(), 1);
        QVERIFY(QMetaObject::invokeMethod(window,
                                          "openComposeLogsFor",
                                          Q_ARG(QVariant, QStringLiteral("webshop")),
                                          Q_ARG(QVariant, QStringLiteral("/home/user/webshop/docker-compose.yml"))));
        QTest::qWait(200);

        QVERIFY2(warnings.isEmpty(), qPrintable(warnings.join(QLatin1Char('\n'))));
    }
};

QTEST_MAIN(QmlTest)
#include "qmltest.moc"
