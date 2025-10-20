cmake_minimum_required(VERSION 3.24)
project(MFCChatApp LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Enable folders in IDE
set_property(GLOBAL PROPERTY USE_FOLDERS ON)

add_subdirectory(common)
add_subdirectory(server)
# MFC client is Windows-only; the folder will contain a VS project file
add_subdirectory(client)
