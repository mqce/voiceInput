cmake_minimum_required(VERSION 3.25)
project(voiceinput_env_smoke LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(nlohmann_json CONFIG REQUIRED)
find_package(yaml-cpp CONFIG REQUIRED)

add_executable(voiceinput_env_smoke main.cpp)
target_link_libraries(voiceinput_env_smoke PRIVATE nlohmann_json::nlohmann_json yaml-cpp::yaml-cpp)
