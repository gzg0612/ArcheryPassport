cmake_minimum_required(VERSION 3.16)
if(CMAKE_HOST_WIN32 AND CMAKE_GENERATOR MATCHES "Ninja")
    # Bound concurrent compiler processes on Windows hosts.
    set_property(GLOBAL PROPERTY JOB_POOLS archery_compile=4)
    set(CMAKE_JOB_POOL_COMPILE archery_compile)
endif()
include($ENV{IDF_PATH}/tools/cmake/project.cmake)

idf_build_set_property(MINIMAL_BUILD ON)
project(FoloToy-AI-Passport)
