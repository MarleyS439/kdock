// SPDX-License-Identifier: LicenseRef-KDock-Proprietary
#include <QApplication>
#include <QCommandLineParser>
#include <QIcon>
#include <QMenu>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QTimer>

#include <KAboutData>
#include <KDBusService>
#include <KIconTheme>
#include <KLocalizedQmlContext>
#include <KLocalizedString>
#include <KStatusNotifierItem>
#include <KWindowSystem>

#include "dockerclient.h"
#include "sampledata.h"

#ifndef KDOCK_VERSION
#define KDOCK_VERSION "1.0.0"
#endif

static const auto kAppId = QStringLiteral("io.github.marleys439.kdock");
static const auto kTrayIcon = QStringLiteral("io.github.marleys439.kdock-symbolic");

int main(int argc, char *argv[])
{
    KIconTheme::initTheme();
    QApplication app(argc, argv);
    KLocalizedString::setApplicationDomain("kdock");

    if (qEnvironmentVariableIsEmpty("QT_QUICK_CONTROLS_STYLE")) {
        QQuickStyle::setStyle(QStringLiteral("org.kde.desktop"));
    }

    KAboutData aboutData(QStringLiteral("kdock"),
                         i18n("KDock"),
                         QStringLiteral(KDOCK_VERSION),
                         i18n("Manage Docker containers, images, volumes and networks in KDE Plasma"),
                         KAboutLicense::Custom,
                         i18n("© 2026 MarleyS439"),
                         QString(),
                         QStringLiteral("https://github.com/MarleyS439/kdock"));
    aboutData.setLicenseText(i18n("Proprietary software. You may download and use it for free, but not redistribute, modify or sell it.\n\n"
                                  "Full terms: %1",
                                  QStringLiteral("https://github.com/MarleyS439/kdock/blob/main/LICENSE")));
    aboutData.setBugAddress(QByteArrayLiteral("https://github.com/MarleyS439/kdock/issues"));
    aboutData.setOrganizationDomain(QByteArrayLiteral("marleys439.github.io"));
    aboutData.setDesktopFileName(kAppId);
    KAboutData::setApplicationData(aboutData);

    QApplication::setWindowIcon(QIcon::fromTheme(kAppId, QIcon(QStringLiteral(":/icons/io.github.marleys439.kdock.svg"))));

    QCommandLineParser parser;
    aboutData.setupCommandLine(&parser);
    QCommandLineOption mockOpt(QStringLiteral("mock"), i18n("Show built-in sample data instead of the real Docker host. Nothing is changed."));
    parser.addOption(mockOpt);
    parser.process(app);
    aboutData.processCommandLine(&parser);

    // Screenshots for the documentation (see tools/screenshots.sh):
    // KDOCK_SCREENSHOT=out.png, optional KDOCK_SCREENSHOT_SECTION=containers|images|volumes|networks|system|logs,
    // KDOCK_SCREENSHOT_SIZE=1152x720 and KDOCK_SCREENSHOT_DELAY=ms.
    // Screenshot mode always uses the sample data, so real containers never show up.
    const QString screenshotPath = qEnvironmentVariable("KDOCK_SCREENSHOT");
    const bool screenshotMode = !screenshotPath.isEmpty();
    const bool sampleData = screenshotMode || parser.isSet(mockOpt) || qEnvironmentVariableIntValue("KDOCK_MOCK") == 1;

    KDBusService dbusService(screenshotMode ? KDBusService::Multiple : KDBusService::Unique);

    DockerClient dockerClient(sampleData);
    dockerClient.setShowSampleNotice(!screenshotMode);

    QQmlApplicationEngine engine;
    KLocalization::setupLocalizedContext(&engine);
    engine.rootContext()->setContextProperty(QStringLiteral("dockerClient"), &dockerClient);
    engine.loadFromModule("app.kdock", "Main");

    if (engine.rootObjects().isEmpty()) {
        return 1;
    }

    auto *mainWindow = qobject_cast<QQuickWindow *>(engine.rootObjects().first());

    if (screenshotMode && mainWindow) {
        const QStringList size = qEnvironmentVariable("KDOCK_SCREENSHOT_SIZE", QStringLiteral("1152x720")).split(QLatin1Char('x'));
        mainWindow->resize(size.value(0).toInt(), size.value(1).toInt());
        const QString section = qEnvironmentVariable("KDOCK_SCREENSHOT_SECTION");
        if (section == QLatin1String("logs")) {
            QMetaObject::invokeMethod(mainWindow, "openSection", Q_ARG(QVariant, QStringLiteral("containers")));
            QTimer::singleShot(500, mainWindow, [mainWindow] {
                QMetaObject::invokeMethod(mainWindow,
                                          "openLogsFor",
                                          Q_ARG(QVariant, SampleData::logsTargetId()),
                                          Q_ARG(QVariant, SampleData::logsTargetName()));
            });
        } else if (!section.isEmpty()) {
            QMetaObject::invokeMethod(mainWindow, "openSection", Q_ARG(QVariant, section));
        }
        const int delay = qEnvironmentVariableIntValue("KDOCK_SCREENSHOT_DELAY");
        QTimer::singleShot(delay > 0 ? delay : 2500, mainWindow, [mainWindow, screenshotPath] {
            mainWindow->grabWindow().save(screenshotPath);
            QCoreApplication::quit();
        });
        return app.exec();
    }

    auto toggleWindow = [mainWindow]() {
        if (!mainWindow) {
            return;
        }
        if (mainWindow->isVisible() && mainWindow->isActive()) {
            mainWindow->hide();
        } else {
            mainWindow->show();
            mainWindow->raise();
            mainWindow->requestActivate();
            KWindowSystem::activateWindow(mainWindow);
        }
    };

    QObject::connect(&dbusService, &KDBusService::activateRequested, &app, [mainWindow](const QStringList &, const QString &) {
        if (mainWindow) {
            mainWindow->show();
            mainWindow->raise();
            mainWindow->requestActivate();
            KWindowSystem::activateWindow(mainWindow);
        }
    });

    auto *tray = new KStatusNotifierItem(QStringLiteral("kdock"), &app);
    tray->setCategory(KStatusNotifierItem::ApplicationStatus);
    tray->setStatus(KStatusNotifierItem::Active);
    tray->setIconByName(kTrayIcon);
    tray->setTitle(i18n("KDock"));
    tray->setStandardActionsEnabled(false);

    auto *trayMenu = new QMenu();
    QAction *openAction = trayMenu->addAction(QIcon::fromTheme(QStringLiteral("window-restore")), i18n("Show / Hide KDock"));
    QAction *refreshAction = trayMenu->addAction(QIcon::fromTheme(QStringLiteral("view-refresh")), i18n("Refresh"));
    trayMenu->addSeparator();
    QAction *quitAction = trayMenu->addAction(QIcon::fromTheme(QStringLiteral("application-exit")), i18n("Quit"));
    tray->setContextMenu(trayMenu);

    QObject::connect(tray, &KStatusNotifierItem::activateRequested, &app, [toggleWindow](bool, const QPoint &) {
        toggleWindow();
    });
    QObject::connect(openAction, &QAction::triggered, &app, toggleWindow);
    QObject::connect(refreshAction, &QAction::triggered, &dockerClient, &DockerClient::refreshAll);
    QObject::connect(quitAction, &QAction::triggered, &app, &QApplication::quit);

    auto updateTrayTooltip = [tray, &dockerClient]() {
        if (!dockerClient.daemonRunning()) {
            tray->setToolTip(kTrayIcon, i18n("KDock"), i18n("Docker daemon offline"));
        } else {
            tray->setToolTip(kTrayIcon,
                             i18n("KDock"),
                             i18n("%1 running • %2 total containers", dockerClient.runningCount(), dockerClient.totalContainers()));
        }
    };
    QObject::connect(&dockerClient, &DockerClient::countsChanged, tray, updateTrayTooltip);
    QObject::connect(&dockerClient, &DockerClient::stateChanged, tray, updateTrayTooltip);
    updateTrayTooltip();

    return app.exec();
}
