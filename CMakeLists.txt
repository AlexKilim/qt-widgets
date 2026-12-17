cmake_minimum_required(VERSION 3.16)
project(akwidgets VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
find_package(Qt6 6.8 REQUIRED COMPONENTS Widgets)
qt_standard_project_setup(REQUIRES 6.8)

add_library(akwidgets STATIC
    include/akwidgets/CheckFilterButton.h
    include/akwidgets/PageDump.h
    include/akwidgets/TableColumns.h
    src/CheckFilterButton.cpp
    src/PageDump.cpp
    src/TableColumns.cpp)
add_library(akwidgets::widgets ALIAS akwidgets)
set_target_properties(akwidgets PROPERTIES POSITION_INDEPENDENT_CODE ON)
target_compile_features(akwidgets PUBLIC cxx_std_17)
target_include_directories(akwidgets PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(akwidgets PUBLIC Qt6::Widgets)

if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_SOURCE_DIR)
    qt_add_executable(widget_gallery gallery.cpp)
    target_link_libraries(widget_gallery PRIVATE akwidgets::widgets)
    qt_add_executable(page_dump_example page_dump_example.cpp)
    target_link_libraries(page_dump_example PRIVATE akwidgets::widgets)

    include(CTest)
    if(BUILD_TESTING)
        find_package(Qt6 6.8 REQUIRED COMPONENTS Test)
        set(qt_path "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>")
        foreach(test check_filter_button_test page_dump_test table_columns_test)
            qt_add_executable(${test} tests/${test}.cpp)
            if(MSVC)
                target_sources(${test} PRIVATE tests/crt_reports.cpp)
            endif()
            target_link_libraries(${test} PRIVATE akwidgets::widgets Qt6::Test)
            add_test(NAME ${test} COMMAND ${test})
            set_tests_properties(${test} PROPERTIES
                ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
                ENVIRONMENT_MODIFICATION "${qt_path}")
        endforeach()
        # The applications select the offscreen platform themselves when they get --dump.
        foreach(app_pages IN ITEMS "page_dump_example:summary,data" "widget_gallery:status,filter,colours")
            string(REPLACE ":" ";" app_pages "${app_pages}")
            list(GET app_pages 0 app)
            list(GET app_pages 1 pages)
            string(REPLACE "," "\;" pages "${pages}")
            add_test(NAME ${app}_dump COMMAND ${CMAKE_COMMAND} -DAPP=$<TARGET_FILE:${app}>
                -DDIR=${CMAKE_CURRENT_BINARY_DIR}/dump/${app} -DPAGES=${pages}
                -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/check_page_dump.cmake)
            set_tests_properties(${app}_dump PROPERTIES ENVIRONMENT_MODIFICATION "${qt_path}")
        endforeach()
    endif()
endif()
