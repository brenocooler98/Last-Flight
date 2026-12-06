cmake_minimum_required(VERSION 3.22.1)

project(lastflight C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(native_app_glue STATIC
    ${ANDROID_NDK}/sources/android/native_app_glue/android_native_app_glue.c
)
target_include_directories(native_app_glue PUBLIC
    ${ANDROID_NDK}/sources/android/native_app_glue
)

add_library(lastflight SHARED
    main.cpp
    Game.cpp
    Renderer.cpp
)

target_compile_options(lastflight PRIVATE -Wall -Wextra)

set(CMAKE_SHARED_LINKER_FLAGS "${CMAKE_SHARED_LINKER_FLAGS} -u ANativeActivity_onCreate")

target_link_libraries(lastflight
    native_app_glue
    android
    EGL
    GLESv2
    log
)
