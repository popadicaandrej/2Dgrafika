cmake_minimum_required(VERSION 3.10)
project(KlimaApp)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_subdirectory(external/glfw-3.4)

include_directories(${CMAKE_SOURCE_DIR}/include)

add_executable(${PROJECT_NAME}
    src/main.cpp
    src/glad.c
)

target_link_libraries(${PROJECT_NAME}
    glfw
    opengl32
)
