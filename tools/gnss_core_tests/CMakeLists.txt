cmake_minimum_required(VERSION 3.16)
project(gnss_core_tests LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(GNSS_CORE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../../app/src/main/cpp)

add_executable(
    gnss_core_tests
    gnss_core_tests.cpp
    ${GNSS_CORE_DIR}/gnss/SkyPlot.cpp
    ${GNSS_CORE_DIR}/gnss/SatelliteManager.cpp
    ${GNSS_CORE_DIR}/gnss/SignalAnalyzer.cpp
    ${GNSS_CORE_DIR}/gnss/GnssEngine.cpp
)

target_include_directories(gnss_core_tests PRIVATE ${GNSS_CORE_DIR})
target_compile_options(gnss_core_tests PRIVATE -g -O0 -Wall -Wextra)

enable_testing()
add_test(NAME gnss_core_tests COMMAND gnss_core_tests)
