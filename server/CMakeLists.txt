add_executable(chat_server
    src/main.cpp
    src/server.h
    src/server.cpp
)

target_link_libraries(chat_server PRIVATE chat_common)

if (WIN32)
    target_link_libraries(chat_server PRIVATE ws2_32)
endif()
