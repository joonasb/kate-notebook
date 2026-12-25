cmake_minimum_required(VERSION 3.25)

project(KateNotebook
    VERSION 0.1.0
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Core)

add_executable(kate-notebook
    src/main.cpp
    src/notebook_parser.cpp
    src/notebook_serializer.cpp
)

target_link_libraries(kate-notebook
    PRIVATE
    Qt6::Core
)
