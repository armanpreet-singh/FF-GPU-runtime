cmake_minimum_required(VERSION 3.20)
project(ff_gpu_wgl_capability_probe LANGUAGES CXX)

add_executable(ff-gpu-wgl-capability-probe wgl_capability_probe.cpp)
target_compile_features(ff-gpu-wgl-capability-probe PRIVATE cxx_std_20)
target_link_libraries(ff-gpu-wgl-capability-probe PRIVATE opengl32 gdi32 user32)

if(MSVC)
  target_compile_options(ff-gpu-wgl-capability-probe PRIVATE /W4 /permissive-)
else()
  target_compile_options(ff-gpu-wgl-capability-probe PRIVATE -Wall -Wextra -Wpedantic)
endif()
