# SPDX-License-Identifier: LicenseRef-KDock-Proprietary
add_library(kdockcore STATIC
    containermodel.h containermodel.cpp
    imagemodel.h imagemodel.cpp
    resourcemodel.h resourcemodel.cpp
    composemodel.h composemodel.cpp
    dockerparser.h dockerparser.cpp
    sampledata.h sampledata.cpp
    dockerclient.h dockerclient.cpp
)

target_compile_definitions(kdockcore PRIVATE TRANSLATION_DOMAIN="kdock")
target_include_directories(kdockcore PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(kdockcore PUBLIC
    Qt6::Core Qt6::Gui
    KF6::I18n
)
