cmake_minimum_required(VERSION 3.16)

project(chat_server_1 LANGUAGES CXX)
include(FetchContent)

FetchContent_Declare(
    nlohmann_json
    GIT_REPOSITORY https://github.com/nlohmann/json.git
    GIT_TAG v3.11.2  # Укажите нужную версию
)

FetchContent_MakeAvailable(nlohmann_json)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(chat_server_1 main.cpp
    tcp_server_functions.h)

include(GNUInstallDirs)
target_link_libraries(chat_server_1 PRIVATE nlohmann_json::nlohmann_json)
install(TARGETS chat_server_1
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
