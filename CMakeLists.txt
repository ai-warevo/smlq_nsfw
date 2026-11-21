cmake_minimum_required(VERSION 3.21)

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_LIST_DIR}")

include(cmake/ProjectConfig)
aw_project_config(NAME smlq NS aw::smlq)
project(${AW_PROJECT_NAME} VERSION ${AW_PROJECT_VERSION} LANGUAGES CXX)

# Compiler warnings (must come after project() so CMAKE_CXX_COMPILER_ID is known).
if(MSVC)
    set(AW_WARNINGS /W4)
else()
    set(AW_WARNINGS -Wall -Wextra -Wpedantic)
endif()

# Core logic lives in a library so the tests can link it; main.cpp stays trivial.
include(cmake/CoreLibrary)
aw_core_library(NAME smlq ID smlq)

add_executable(smlq src/main.cpp)
target_link_libraries(smlq PRIVATE aw::smlq::smlq_core)
target_compile_options(smlq PRIVATE ${AW_WARNINGS})

# Tests exist only if the project was generated with tests (the tests/ directory is optional).
include(cmake/Tests)
aw_setup_tests()
