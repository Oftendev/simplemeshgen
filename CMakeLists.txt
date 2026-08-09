cmake_minimum_required(VERSION 3.23)
project(MySimpleMeshProject VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(mesh)
target_sources(mesh
  PRIVATE
    mesh.cpp
  PUBLIC
    FILE_SET HEADERS
    FILES
      mesh.h
)

add_library(simple_mesh_in_box)
target_sources(simple_mesh_in_box
  PRIVATE
    simple_mesh_in_box.cpp
  PUBLIC
    FILE_SET HEADERS
    FILES
      simple_mesh_in_box.h
)

target_link_libraries(simple_mesh_in_box PRIVATE mesh)

add_executable(MySimpleMesh)

target_sources(MySimpleMesh
  PRIVATE
    main.cpp
)

target_link_libraries(MySimpleMesh PRIVATE simple_mesh_in_box)