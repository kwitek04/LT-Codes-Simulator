cmake_minimum_required(VERSION 3.14)

project(LTCode VERSION 1.0 DESCRIPTION "LT Code GUI")

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED True)

find_package(SFML 2.5 COMPONENTS graphics window system REQUIRED)

include(FetchContent)

FetchContent_Declare(
    imgui
    GIT_REPOSITORY https://github.com/ocornut/imgui.git
    GIT_TAG v1.90.4 
)
FetchContent_MakeAvailable(imgui)

FetchContent_GetProperties(imgui)
set(IMGUI_DIR ${imgui_SOURCE_DIR})

FetchContent_Declare(
    imgui_sfml
    GIT_REPOSITORY https://github.com/SFML/imgui-sfml.git
    GIT_TAG 2.6.x
)
FetchContent_MakeAvailable(imgui_sfml)

add_executable(LTCode 
    main.cpp 
    LTCode.cpp
    VisualizerApp.cpp
)

target_link_libraries(LTCode PRIVATE 
    sfml-graphics 
    sfml-window 
    sfml-system 
    ImGui-SFML::ImGui-SFML
    comdlg32
)