cmake_minimum_required(VERSION 3.24)
project(vendor_host LANGUAGES CXX)

# A host of a copied solver/ (foundation decision 31): the gate copies this directory's two files beside the copy.
add_subdirectory(solver)
add_executable(vendor_host main.cpp)
target_link_libraries(vendor_host PRIVATE skeleton_solver::geometry)
