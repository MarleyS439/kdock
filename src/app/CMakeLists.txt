# SPDX-License-Identifier: LicenseRef-KDock-Proprietary
add_executable(kdock main.cpp)

target_compile_definitions(kdock PRIVATE
    TRANSLATION_DOMAIN="kdock"
    KDOCK_VERSION="${PROJECT_VERSION}"
)

qt_add_qml_module(kdock
    URI app.kdock
    VERSION 1.0
    QML_FILES
        qml/Main.qml
        qml/ContainersPage.qml
        qml/ComposePage.qml
        qml/ImagesPage.qml
        qml/VolumesPage.qml
        qml/NetworksPage.qml
        qml/SystemPage.qml
        qml/LogsSheet.qml
        qml/ComposeOutputSheet.qml
        qml/InspectSheet.qml
        qml/RunContainerDialog.qml
)

target_link_libraries(kdock PRIVATE
    kdockcore
    Qt6::Widgets Qt6::Qml Qt6::Quick Qt6::QuickControls2 Qt6::DBus
    KF6::CoreAddons KF6::I18n KF6::I18nQml KF6::DBusAddons
    KF6::StatusNotifierItem KF6::IconThemes KF6::WindowSystem
)

install(TARGETS kdock ${KDE_INSTALL_TARGETS_DEFAULT_ARGS})

# The app icon is also bundled, so the window and sidebar show it even before
# it is installed in the icon theme.
qt_add_resources(kdock "kdock_icons"
    PREFIX "/icons"
    BASE "${CMAKE_SOURCE_DIR}/data"
    FILES "${CMAKE_SOURCE_DIR}/data/io.github.marleys439.kdock.svg"
)
