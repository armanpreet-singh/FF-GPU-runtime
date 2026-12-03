cmake_minimum_required(VERSION 3.20)

project(ff_gpu_protocol_contract LANGUAGES CXX)

enable_testing()

add_executable(ff-gpu-protocol-contract-tests
    protocol_contract_tests.cpp
)
target_include_directories(ff-gpu-protocol-contract-tests PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../include"
)
target_compile_features(ff-gpu-protocol-contract-tests PRIVATE cxx_std_20)

if(MSVC)
    target_compile_options(ff-gpu-protocol-contract-tests PRIVATE /W4 /permissive-)
else()
    target_compile_options(ff-gpu-protocol-contract-tests PRIVATE
        -Wall -Wextra -Wpedantic
    )
endif()

add_test(NAME ff-gpu-protocol-contract
         COMMAND ff-gpu-protocol-contract-tests)
