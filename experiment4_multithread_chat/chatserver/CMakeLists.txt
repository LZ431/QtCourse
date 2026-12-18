add_library(ChatServerLib STATIC
    serverlogthread.cpp
    serverlogthread.h
    messageworker.cpp
    messageworker.h
    chatservercore.cpp
    chatservercore.h
)

target_include_directories(ChatServerLib PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_SOURCE_DIR}/common
)
target_link_libraries(ChatServerLib PUBLIC
    ChatCommon
    Qt6::Core
    Qt6::Network
)

add_library(ChatServerUi STATIC
    serverwindow.cpp
    serverwindow.h
    serverwindow.ui
)
target_include_directories(ChatServerUi PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
)
target_link_libraries(ChatServerUi PUBLIC
    ChatServerLib
    Qt6::Widgets
    Qt6::Network
)

qt_add_executable(ChatServer
    main.cpp
)
target_link_libraries(ChatServer PRIVATE ChatServerUi)
set_target_properties(ChatServer PROPERTIES WIN32_EXECUTABLE TRUE)
if(WIN32 AND WINDEPLOYQT_EXECUTABLE)
    add_custom_command(TARGET ChatServer POST_BUILD
        COMMAND ${WINDEPLOYQT_EXECUTABLE}
            --no-translations
            $<TARGET_FILE:ChatServer>
        COMMENT "Deploying Qt runtime for ChatServer"
    )
endif()

