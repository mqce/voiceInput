cmake_minimum_required(VERSION 3.25)
project(voiceinput LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(nlohmann_json CONFIG REQUIRED)
find_package(yaml-cpp CONFIG REQUIRED)

# vcpkg installs whisper-cpp with config at share/whisper-cpp/whisper-config.cmake (package name "whisper")
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tools/vcpkg/installed/x64-windows/share/whisper-cpp/whisper-config.cmake")
  set(whisper_DIR "${CMAKE_CURRENT_SOURCE_DIR}/tools/vcpkg/installed/x64-windows/share/whisper-cpp")
endif()
find_package(whisper CONFIG QUIET)
if(NOT whisper_FOUND)
  find_package(whisper-cpp CONFIG QUIET)
endif()

set(VOICEINPUT_SOURCES
  src/main.cpp
  src/AppController.cpp
  src/HotkeyService.cpp
  src/AudioCapture.cpp
  src/SttService.cpp
  src/PromptResolver.cpp
  src/LlmService.cpp
  src/TextInjector.cpp
  src/UiOverlay.cpp
  src/ConfigStore.cpp
)

add_executable(voiceinput ${VOICEINPUT_SOURCES})

target_include_directories(voiceinput PRIVATE include)

target_link_libraries(
  voiceinput
  PRIVATE
    nlohmann_json::nlohmann_json
    yaml-cpp::yaml-cpp
    user32
    gdi32
    psapi
    winhttp
    winmm
)

if(TARGET whisper)
  target_link_libraries(voiceinput PRIVATE whisper)
  target_compile_definitions(voiceinput PRIVATE VOICEINPUT_HAS_WHISPER=1)
elseif(TARGET whisper-cpp::whisper-cpp)
  target_link_libraries(voiceinput PRIVATE whisper-cpp::whisper-cpp)
  target_compile_definitions(voiceinput PRIVATE VOICEINPUT_HAS_WHISPER=1)
endif()
