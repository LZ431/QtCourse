add_library(ChatCommon STATIC
    chatprotocol.cpp
    chatprotocol.h
)

target_include_directories(ChatCommon PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
)
target_link_libraries(ChatCommon PUBLIC Qt6::Core)

