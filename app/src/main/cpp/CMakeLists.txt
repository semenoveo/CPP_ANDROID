cmake_minimum_required(VERSION 3.22.1)

project(cppandroid)

add_library(
    cppandroid
    SHARED
    native-lib.cpp
    jni/GnssBridge.cpp
    gnss/SkyPlot.cpp
    gnss/SatelliteManager.cpp
    gnss/SignalAnalyzer.cpp
    gnss/GnssEngine.cpp
)

target_include_directories(cppandroid PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

# Debug-сборка Gradle уже передаёт -g. Явный -O0 упрощает пошаговую отладку.
target_compile_options(cppandroid PRIVATE -g -O0)
target_compile_features(cppandroid PRIVATE cxx_std_17)

find_library(log-lib log)
target_link_libraries(cppandroid ${log-lib})
