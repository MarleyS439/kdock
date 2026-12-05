# SPDX-License-Identifier: LicenseRef-KDock-Proprietary
add_executable(parsertest parsertest.cpp)
target_link_libraries(parsertest PRIVATE kdockcore Qt6::Test)
add_test(NAME parsertest COMMAND parsertest)
set_tests_properties(parsertest PROPERTIES ENVIRONMENT "LANGUAGE=en;LC_ALL=C.UTF-8")

add_executable(qmltest qmltest.cpp)
target_compile_definitions(qmltest PRIVATE KDOCK_SOURCE_DIR="${CMAKE_SOURCE_DIR}")
target_link_libraries(qmltest PRIVATE kdockcore Qt6::Test Qt6::Widgets Qt6::Qml Qt6::Quick Qt6::QuickControls2 KF6::I18nQml)
add_test(NAME qmltest COMMAND qmltest)
set_tests_properties(qmltest PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen;LANGUAGE=en;LC_ALL=C.UTF-8")
qt_add_resources(qmltest "kdock_test_icons"
    PREFIX "/icons"
    BASE "${CMAKE_SOURCE_DIR}/data"
    FILES "${CMAKE_SOURCE_DIR}/data/io.github.marleys439.kdock.svg"
)
