cmake_minimum_required(VERSION 3.24)

project(MFCClient LANGUAGES CXX)

if (WIN32)
    set(CMAKE_MFC_FLAG 2) # Use MFC in a shared DLL

    add_executable(mfc_client WIN32
        src/main.cpp
        src/App.h
        src/App.cpp
        src/MainDlg.h
        src/MainDlg.cpp
        src/resource.h
        res/resource.rc
    )

    target_link_libraries(mfc_client PRIVATE chat_common)
    target_include_directories(mfc_client PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)

    target_compile_definitions(mfc_client PRIVATE UNICODE _UNICODE)
endif()
