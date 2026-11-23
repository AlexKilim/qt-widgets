cmake_minimum_required(VERSION 3.16)
project(akwidgets VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
find_package(Qt6 6.8 REQUIRED COMPONENTS Widgets)
qt_standard_project_setup(REQUIRES 6.8)

add_library(akwidgets STATIC
    include/akwidgets/CheckFilterButton.h
    src/CheckFilterButton.cpp)
add_library(akwidgets::widgets ALIAS akwidgets)
set_target_properties(akwidgets PROPERTIES POSITION_INDEPENDENT_CODE ON)
target_compile_features(akwidgets PUBLIC cxx_std_17)
target_include_directories(akwidgets PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(akwidgets PUBLIC Qt6::Widgets)

if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_SOURCE_DIR)
    qt_add_executable(widget_gallery gallery.cpp)
    target_link_libraries(widget_gallery PRIVATE akwidgets::widgets)

    include(CTest)
    if(BUILD_TESTING)
        find_package(Qt6 6.8 REQUIRED COMPONENTS Test)
        qt_add_executable(check_filter_button_test tests/check_filter_button_test.cpp)
        target_link_libraries(check_filter_button_test PRIVATE akwidgets::widgets Qt6::Test)
        add_test(NAME check_filter_button_test COMMAND check_filter_button_test)
        set_tests_properties(check_filter_button_test PROPERTIES
            ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
            ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>")
    endif()
endif()
