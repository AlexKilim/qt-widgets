cmake_minimum_required(VERSION 3.16)
project(akwidgets VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
find_package(Qt6 6.8 REQUIRED COMPONENTS Widgets)
qt_standard_project_setup(REQUIRES 6.8)

add_library(akwidgets INTERFACE)
add_library(akwidgets::widgets ALIAS akwidgets)
target_compile_features(akwidgets INTERFACE cxx_std_17)
target_include_directories(akwidgets INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(akwidgets INTERFACE Qt6::Widgets)

if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_SOURCE_DIR)
    qt_add_executable(widget_gallery gallery.cpp)
    target_link_libraries(widget_gallery PRIVATE akwidgets::widgets)
endif()
