cmake_minimum_required(VERSION 3.10)
project(MatrixSemestral)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

set(THREADS_PREFER_PTHREAD_FLAG ON)
find_package(Threads REQUIRED)

set(SOURCES
    main.cpp
    matrix.cpp
    matrix.hpp
)

add_executable(semestralka ${SOURCES})
target_link_libraries(semestralka Threads::Threads)