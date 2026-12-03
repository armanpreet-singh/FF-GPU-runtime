cmake_minimum_required(VERSION 3.20)

project(ff_gpu_adapter_probe LANGUAGES CXX)

if(NOT WIN32)
    message(FATAL_ERROR "ff-gpu-adapter-probe currently requires Windows and DXGI.")
endif()

add_executable(ff-gpu-adapter-probe adapter_probe.cpp)

target_compile_features(ff-gpu-adapter-probe PRIVATE cxx_std_20)
target_compile_definitions(ff-gpu-adapter-probe PRIVATE
    WIN32_LEAN_AND_MEAN
    NOMINMAX
    UNICODE
    _UNICODE
)
target_link_libraries(ff-gpu-adapter-probe PRIVATE dxgi ole32)

if(MSVC)
    target_compile_options(ff-gpu-adapter-probe PRIVATE /W4 /permissive-)
else()
    target_compile_options(ff-gpu-adapter-probe PRIVATE
        -Wall -Wextra -Wpedantic
    )
endif()
