cmake_minimum_required(VERSION 3.25)

project(KateNotebook
    VERSION 0.1.0
    LANGUAGES CXX
)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(CTest)

find_package(Qt6 REQUIRED COMPONENTS Core)

add_library(kate-notebook-core
    src/notebook_parser.cpp
    src/notebook_serializer.cpp
)

set_target_properties(kate-notebook-core PROPERTIES
    POSITION_INDEPENDENT_CODE ON
)

target_include_directories(kate-notebook-core
    PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(kate-notebook-core
    PUBLIC
    Qt6::Core
)

add_executable(kate-notebook
    src/main.cpp
)

target_link_libraries(kate-notebook
    PRIVATE
    kate-notebook-core
)

find_package(KF6TextEditor REQUIRED)
find_package(KF6CoreAddons REQUIRED)

add_library(katenotebookplugin MODULE
    src/plugin/plugin.cpp
    src/plugin/plugin.h
    src/plugin/notebook_view.cpp
    src/plugin/notebook_view.h
)

set_target_properties(katenotebookplugin PROPERTIES
    AUTOMOC ON
    PREFIX ""
    LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/plugins/kf6/ktexteditor
)

target_link_libraries(katenotebookplugin
    PRIVATE
    kate-notebook-core
    KF6::TextEditor
    KF6::CoreAddons
)

if(BUILD_TESTING)
    find_package(Catch2 3 REQUIRED)

    add_executable(kate-notebook-tests
        tests/test_notebook_parser.cpp
        tests/test_notebook_serializer.cpp
    )

    target_link_libraries(kate-notebook-tests
        PRIVATE
        kate-notebook-core
        Catch2::Catch2WithMain
    )

    include(Catch)
    catch_discover_tests(kate-notebook-tests)
endif()
