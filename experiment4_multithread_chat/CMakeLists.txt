cmake_minimum_required(VERSION 3.21)

project(QtMultithreadChat
    VERSION 1.0.0
    DESCRIPTION "Qt multi-threaded multi-user chat room experiment"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Qt6 6.7 REQUIRED COMPONENTS Core Network Widgets Test)

qt_standard_project_setup()

set(CMAKE_AUTOUIC_SEARCH_PATHS
    ${CMAKE_CURRENT_SOURCE_DIR}/chatserver
    ${CMAKE_CURRENT_SOURCE_DIR}/chatclient
)

if(WIN32)
    find_program(WINDEPLOYQT_EXECUTABLE
        NAMES windeployqt windeployqt.exe
        HINTS ${QT6_INSTALL_PREFIX}/bin
    )
endif()

add_subdirectory(common)
add_subdirectory(chatserver)
add_subdirectory(chatclient)

include(CTest)
if(BUILD_TESTING)
    add_subdirectory(tests)
endif()

set(HOSPITAL_UI_FORMS
    chatserver/serverwindow.ui
    chatclient/clientwindow.ui
)

qt_add_executable(CaptureScreenshots
    tools/capture_screenshots.cpp
    chatserver/serverwindow.cpp
    chatserver/serverwindow.h
    chatclient/clientwindow.cpp
    chatclient/clientwindow.h
    ${HOSPITAL_UI_FORMS}
)
target_include_directories(CaptureScreenshots PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(CaptureScreenshots PRIVATE
    ChatCommon
    ChatServerLib
    ChatClientLib
    Qt6::Widgets
    Qt6::Network
    Qt6::Test
)
set_target_properties(CaptureScreenshots PROPERTIES WIN32_EXECUTABLE FALSE)

