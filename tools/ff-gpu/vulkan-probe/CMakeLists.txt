cmake_minimum_required(VERSION 3.20)

project(ff_gpu_vulkan_probe LANGUAGES CXX)

if(NOT WIN32)
    message(FATAL_ERROR "ff-gpu-vulkan-probe currently requires Windows.")
endif()

find_package(Vulkan REQUIRED)

add_executable(ff-gpu-vulkan-probe vulkan_probe.cpp)
target_compile_features(ff-gpu-vulkan-probe PRIVATE cxx_std_20)

add_executable(ff-gpu-vulkan-present-probe vulkan_present_probe.cpp)
target_compile_features(ff-gpu-vulkan-present-probe PRIVATE cxx_std_20)
target_compile_definitions(ff-gpu-vulkan-probe PRIVATE
    WIN32_LEAN_AND_MEAN
    NOMINMAX
)
target_link_libraries(ff-gpu-vulkan-probe PRIVATE Vulkan::Vulkan)
target_link_libraries(ff-gpu-vulkan-present-probe PRIVATE Vulkan::Vulkan user32 gdi32)

if(MSVC)
    target_compile_options(ff-gpu-vulkan-probe PRIVATE /W4 /permissive-)
    target_compile_options(ff-gpu-vulkan-present-probe PRIVATE /W4 /permissive-)
else()
    target_compile_options(ff-gpu-vulkan-probe PRIVATE -Wall -Wextra -Wpedantic)
    target_compile_options(ff-gpu-vulkan-present-probe PRIVATE -Wall -Wextra -Wpedantic)
endif()
