add_library(chat_common
    include/chat/protocol.h
    src/protocol.cpp
)

target_include_directories(chat_common PUBLIC include)

if (WIN32)
    target_compile_definitions(chat_common PUBLIC _WIN32_WINNT=0x0A00)
endif()
