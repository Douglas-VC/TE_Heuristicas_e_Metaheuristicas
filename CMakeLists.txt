cmake_minimum_required(VERSION 3.14)
project(HME_TE)

set(CMAKE_BUILD_WITH_INSTALL_RPATH TRUE)
set(CMAKE_INSTALL_RPATH "$ORIGIN/../third_party/or-tools/lib")

set(CMAKE_CXX_STANDARD 20)

add_compile_definitions(SOURCE_DIR="${CMAKE_SOURCE_DIR}")

list(PREPEND CMAKE_PREFIX_PATH "${CMAKE_CURRENT_SOURCE_DIR}/third_party/or-tools/lib/cmake")
set(absl_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third_party/or-tools/lib/cmake/absl")

find_package(ortools REQUIRED)

file(GLOB REPAIR_OPERATORS
        "${CMAKE_CURRENT_SOURCE_DIR}/repair_operators/*.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/repair_operators/*.h"
)

add_executable(HME_TE main.cpp
        mdkp.h
        parser/parser.cpp
        parser/parser.h
        ChuBeasleyMKPSolver.cpp
        ChuBeasleyMKPSolver.h
        HBDESolver.cpp
        HBDESolver.h
        ${REPAIR_OPERATORS}
)

target_link_libraries(HME_TE PRIVATE ortools::ortools)
