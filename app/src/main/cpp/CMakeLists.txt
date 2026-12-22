cmake_minimum_required(VERSION 3.22.1)

project(cppandroid)

add_library(
    cppandroid
    SHARED
    native-lib.cpp
)

# Debug-сборка Gradle уже передаёт -g. Явный -O0 упрощает пошаговую отладку.
target_compile_options(cppandroid PRIVATE -g -O0)

find_library(log-lib log)
target_link_libraries(cppandroid ${log-lib})
