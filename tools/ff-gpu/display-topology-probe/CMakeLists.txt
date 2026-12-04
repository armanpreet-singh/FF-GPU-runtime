cmake_minimum_required(VERSION 3.20)
project(ff_gpu_display_topology_probe LANGUAGES CXX)

if(NOT WIN32)
    message(FATAL_ERROR "ff-gpu-display-topology-probe requires Windows.")
endif()

add_executable(ff-gpu-display-topology-probe display_topology_probe.cpp)
target_compile_features(ff-gpu-display-topology-probe PRIVATE cxx_std_20)
target_compile_definitions(ff-gpu-display-topology-probe PRIVATE UNICODE _UNICODE)
target_link_libraries(ff-gpu-display-topology-probe PRIVATE user32)

if(MSVC)
    target_compile_options(ff-gpu-display-topology-probe PRIVATE /W4 /permissive-)
else()
    target_compile_options(ff-gpu-display-topology-probe PRIVATE -Wall -Wextra -Wpedantic)
endif()
