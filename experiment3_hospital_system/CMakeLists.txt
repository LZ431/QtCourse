cmake_minimum_required(VERSION 3.21)

project(HospitalSystem
    VERSION 1.0.0
    DESCRIPTION "Qt SQL View/Model hospital patient management experiment"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Qt6 6.7 REQUIRED COMPONENTS Widgets Sql Test)

qt_standard_project_setup()

set(CMAKE_AUTOUIC_SEARCH_PATHS
    ${CMAKE_CURRENT_SOURCE_DIR}/ui
    ${CMAKE_CURRENT_SOURCE_DIR}/dialogs
)

set(HOSPITAL_CORE_SOURCES
    database/databasemanager.cpp
    database/databasemanager.h
    services/authservice.cpp
    services/authservice.h
    services/patientrepository.cpp
    services/patientrepository.h
    models/patienttablemodel.cpp
    models/patienttablemodel.h
    models/patientquerymodel.cpp
    models/patientquerymodel.h
    delegates/patientitemdelegate.cpp
    delegates/patientitemdelegate.h
)

set(HOSPITAL_UI_FORMS
    ui/mainwindow.ui
    ui/loginwidget.ui
    ui/welcomewidget.ui
    ui/patientwidget.ui
    dialogs/patienteditdialog.ui
)

qt_add_executable(HospitalSystem
    main.cpp
    mainwindow.cpp
    mainwindow.h
    ui/loginwidget.cpp
    ui/loginwidget.h
    ui/welcomewidget.cpp
    ui/welcomewidget.h
    ui/patientwidget.cpp
    ui/patientwidget.h
    dialogs/patienteditdialog.cpp
    dialogs/patienteditdialog.h
    ${HOSPITAL_UI_FORMS}
    ${HOSPITAL_CORE_SOURCES}
)

target_include_directories(HospitalSystem PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(HospitalSystem PRIVATE Qt6::Widgets Qt6::Sql)
set_target_properties(HospitalSystem PROPERTIES
    WIN32_EXECUTABLE TRUE
)

if(MINGW OR MSVC)
    target_compile_options(HospitalSystem PRIVATE
        $<$<COMPILE_LANGUAGE:CXX>:-Wall;-Wextra;-Wpedantic>
    )
endif()

include(CTest)

if(BUILD_TESTING)
    qt_add_executable(HospitalTests
        tests/test_hospital.cpp
        ${HOSPITAL_UI_FORMS}
        ${HOSPITAL_CORE_SOURCES}
    )
    target_include_directories(HospitalTests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    target_link_libraries(HospitalTests PRIVATE Qt6::Widgets Qt6::Sql Qt6::Test)
    set_target_properties(HospitalTests PROPERTIES WIN32_EXECUTABLE FALSE)
    add_test(NAME hospital_tests COMMAND HospitalTests)
    set_tests_properties(hospital_tests PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
    )
endif()

qt_add_executable(CaptureScreenshots
    tools/capture_screenshots.cpp
    mainwindow.cpp
    mainwindow.h
    ui/loginwidget.cpp
    ui/loginwidget.h
    ui/welcomewidget.cpp
    ui/welcomewidget.h
    ui/patientwidget.cpp
    ui/patientwidget.h
    dialogs/patienteditdialog.cpp
    dialogs/patienteditdialog.h
    ${HOSPITAL_UI_FORMS}
    ${HOSPITAL_CORE_SOURCES}
)
target_include_directories(CaptureScreenshots PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(CaptureScreenshots PRIVATE
    Qt6::Widgets
    Qt6::Sql
    Qt6::Test
)
set_target_properties(CaptureScreenshots PROPERTIES WIN32_EXECUTABLE FALSE)

