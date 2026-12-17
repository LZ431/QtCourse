qt_add_executable(ChatTests
    test_chat.cpp
)

target_include_directories(ChatTests PRIVATE
    ${CMAKE_SOURCE_DIR}/common
    ${CMAKE_SOURCE_DIR}/chatserver
    ${CMAKE_SOURCE_DIR}/chatclient
)
target_link_libraries(ChatTests PRIVATE
    ChatCommon
    ChatServerLib
    ChatClientLib
    Qt6::Test
    Qt6::Network
    Qt6::Core
)
set_target_properties(ChatTests PROPERTIES WIN32_EXECUTABLE FALSE)

add_test(NAME chat_tests COMMAND ChatTests)
set_tests_properties(chat_tests PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
)

