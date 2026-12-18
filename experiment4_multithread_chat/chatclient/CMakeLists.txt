add_library(ChatClientLib STATIC
    chatclientcore.cpp
    chatclientcore.h
)

target_include_directories(ChatClientLib PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_SOURCE_DIR}/common
)
target_link_libraries(ChatClientLib PUBLIC
    ChatCommon
    Qt6::Core
    Qt6::Network
)

add_library(ChatClientUi STATIC
    clientwindow.cpp
    clientwindow.h
    clientwindow.ui
)
target_include_directories(ChatClientUi PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
)
target_link_libraries(ChatClientUi PUBLIC
    ChatClientLib
    Qt6::Widgets
    Qt6::Network
)

qt_add_executable(ChatClient
    main.cpp
)
target_link_libraries(ChatClient PRIVATE ChatClientUi)
set_target_properties(ChatClient PROPERTIES WIN32_EXECUTABLE TRUE)
if(WIN32 AND WINDEPLOYQT_EXECUTABLE)
    add_custom_command(TARGET ChatClient POST_BUILD
        COMMAND ${WINDEPLOYQT_EXECUTABLE}
            --no-translations
            $<TARGET_FILE:ChatClient>
        COMMENT "Deploying Qt runtime for ChatClient"
    )
endif()

