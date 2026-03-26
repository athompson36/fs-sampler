cmake_minimum_required(VERSION 3.24)

project(PadSmith VERSION 0.1.0 LANGUAGES CXX)

option(PADSMITH_ENABLE_JUCE "Build JUCE app shell targets" OFF)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(padsmith_core
    src/core/AppIdentity.cpp
)

target_include_directories(padsmith_core
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_compile_options(padsmith_core
    PRIVATE
        -Wall
        -Wextra
        -Wpedantic
)

add_executable(padsmith_cli
    src/main.cpp
)

target_link_libraries(padsmith_cli
    PRIVATE
        padsmith_core
)

enable_testing()

add_executable(app_identity_test
    tests/app_identity_test.cpp
)

target_link_libraries(app_identity_test
    PRIVATE
        padsmith_core
)

add_test(NAME app_identity_test COMMAND app_identity_test)

if(PADSMITH_ENABLE_JUCE)
    if(NOT DEFINED JUCE_SOURCE_DIR)
        message(FATAL_ERROR "PADSMITH_ENABLE_JUCE=ON requires JUCE_SOURCE_DIR to point at JUCE checkout.")
    endif()
    add_subdirectory(${JUCE_SOURCE_DIR} juce)
    message(STATUS "JUCE configured from: ${JUCE_SOURCE_DIR}")
endif()
