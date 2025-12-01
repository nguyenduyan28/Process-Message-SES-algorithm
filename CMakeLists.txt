cmake_minimum_required(VERSION 3.18)


project(ses_sim  LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(Boost REQUIRED)
find_package(spdlog REQUIRED)
find_package(nlohmann_json REQUIRED)

add_executable(ses_sim
    src/main.cpp
    src/config.cpp
    src/ses_clock.cpp
    src/logger.cpp
    src/session.cpp
    src/node.cpp
    src/sender.cpp
    src/app.cpp
)

target_include_directories(ses_sim PRIVATE
    ${Boost_INCLUDE_DIRS}
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(ses_sim PRIVATE
    Boost::headers
    spdlog::spdlog
    nlohmann_json::nlohmann_json
)

