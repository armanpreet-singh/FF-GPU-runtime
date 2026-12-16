cmake_minimum_required(VERSION 3.20)
project(ff_gpu_host_contracts LANGUAGES C CXX)
enable_testing()
add_executable(ff-gpu-protocol-contract-tests protocol_contract_tests.cpp)
target_include_directories(ff-gpu-protocol-contract-tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../../../include")
target_compile_features(ff-gpu-protocol-contract-tests PRIVATE cxx_std_20)
if(MSVC)
  target_compile_options(ff-gpu-protocol-contract-tests PRIVATE /W4 /permissive-)
else()
  target_compile_options(ff-gpu-protocol-contract-tests PRIVATE -Wall -Wextra -Wpedantic)
endif()
add_test(NAME ff-gpu-protocol-contract COMMAND ff-gpu-protocol-contract-tests)
add_executable(ff-gpu-renderer-backend-contract-tests renderer_backend_contract_tests.c ../../../hw/express-gpu/express_gpu_backend.c)
target_include_directories(ff-gpu-renderer-backend-contract-tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../../../include")
target_compile_features(ff-gpu-renderer-backend-contract-tests PRIVATE c_std_99)
if(MSVC)
  target_compile_options(ff-gpu-renderer-backend-contract-tests PRIVATE /W4)
else()
  target_compile_options(ff-gpu-renderer-backend-contract-tests PRIVATE -Wall -Wextra -Wpedantic)
endif()
add_test(NAME ff-gpu-renderer-backend-contract COMMAND ff-gpu-renderer-backend-contract-tests)

add_executable(ff-gpu-direct-express-scatter-contract-tests
  direct_express_scatter_contract_tests.c
  ../../../hw/direct-express/direct_express_sg.c)
target_include_directories(ff-gpu-direct-express-scatter-contract-tests PRIVATE
  "${CMAKE_CURRENT_SOURCE_DIR}/../../../include")
target_compile_features(ff-gpu-direct-express-scatter-contract-tests PRIVATE c_std_99)
if(MSVC)
  target_compile_options(ff-gpu-direct-express-scatter-contract-tests PRIVATE /W4)
else()
  target_compile_options(ff-gpu-direct-express-scatter-contract-tests PRIVATE -Wall -Wextra -Wpedantic)
endif()
add_test(NAME ff-gpu-direct-express-scatter-contract
  COMMAND ff-gpu-direct-express-scatter-contract-tests)

add_executable(ff-gpu-opengl-capability-contract-tests
  gl_capability_contract_tests.c
  ../../../hw/express-gpu/express_gpu_gl_capabilities.c)
target_include_directories(ff-gpu-opengl-capability-contract-tests PRIVATE
  "${CMAKE_CURRENT_SOURCE_DIR}/../../../include")
target_compile_features(ff-gpu-opengl-capability-contract-tests PRIVATE c_std_99)
if(MSVC)
  target_compile_options(ff-gpu-opengl-capability-contract-tests PRIVATE /W4)
else()
  target_compile_options(ff-gpu-opengl-capability-contract-tests PRIVATE -Wall -Wextra -Wpedantic)
endif()
add_test(NAME ff-gpu-opengl-capability-contract
  COMMAND ff-gpu-opengl-capability-contract-tests)

add_executable(ff-gpu-wgl-capability-contract-tests
  wgl_capability_contract_tests.c
  ../../../hw/express-gpu/express_gpu_wgl_capabilities.c)
target_include_directories(ff-gpu-wgl-capability-contract-tests PRIVATE
  "${CMAKE_CURRENT_SOURCE_DIR}/../../../include")
target_compile_features(ff-gpu-wgl-capability-contract-tests PRIVATE c_std_99)
if(MSVC)
  target_compile_options(ff-gpu-wgl-capability-contract-tests PRIVATE /W4)
else()
  target_compile_options(ff-gpu-wgl-capability-contract-tests PRIVATE -Wall -Wextra -Wpedantic)
endif()
add_test(NAME ff-gpu-wgl-capability-contract
  COMMAND ff-gpu-wgl-capability-contract-tests)

add_executable(ff-gpu-render-startup-contract-tests
  render_startup_contract_tests.c
  ../../../hw/express-gpu/express_gpu_render_startup.c)
target_include_directories(ff-gpu-render-startup-contract-tests PRIVATE
  "${CMAKE_CURRENT_SOURCE_DIR}/../../../include")
target_compile_features(ff-gpu-render-startup-contract-tests PRIVATE c_std_99)
if(MSVC)
  target_compile_options(ff-gpu-render-startup-contract-tests PRIVATE /W4)
else()
  target_compile_options(ff-gpu-render-startup-contract-tests PRIVATE -Wall -Wextra -Wpedantic)
endif()
add_test(NAME ff-gpu-render-startup-contract
  COMMAND ff-gpu-render-startup-contract-tests)

add_executable(ff-gpu-config-payload-contract-tests
  config_payload_contract_tests.c
  ../../../hw/express-gpu/express_gpu_config_payload.c)
target_include_directories(ff-gpu-config-payload-contract-tests PRIVATE
  "${CMAKE_CURRENT_SOURCE_DIR}/../../../include")
target_compile_features(ff-gpu-config-payload-contract-tests PRIVATE c_std_99)
if(MSVC)
  target_compile_options(ff-gpu-config-payload-contract-tests PRIVATE /W4)
else()
  target_compile_options(ff-gpu-config-payload-contract-tests PRIVATE -Wall -Wextra -Wpedantic)
endif()
add_test(NAME ff-gpu-config-payload-contract
  COMMAND ff-gpu-config-payload-contract-tests)

add_executable(ff-gpu-egl-attributes-contract-tests
  egl_attributes_contract_tests.c
  ../../../hw/express-gpu/express_gpu_egl_attributes.c)
target_include_directories(ff-gpu-egl-attributes-contract-tests PRIVATE
  "${CMAKE_CURRENT_SOURCE_DIR}/../../../include")
target_compile_features(ff-gpu-egl-attributes-contract-tests PRIVATE c_std_99)
if(MSVC)
  target_compile_options(ff-gpu-egl-attributes-contract-tests PRIVATE /W4)
else()
  target_compile_options(ff-gpu-egl-attributes-contract-tests PRIVATE -Wall -Wextra -Wpedantic)
endif()
add_test(NAME ff-gpu-egl-attributes-contract
  COMMAND ff-gpu-egl-attributes-contract-tests)

add_executable(ff-gpu-gl-string-payload-contract-tests
  gl_string_payload_contract_tests.c
  ../../../hw/express-gpu/express_gpu_gl_string_payload.c)
target_include_directories(ff-gpu-gl-string-payload-contract-tests PRIVATE
  "${CMAKE_CURRENT_SOURCE_DIR}/../../../include")
target_compile_features(ff-gpu-gl-string-payload-contract-tests PRIVATE c_std_99)
if(MSVC)
  target_compile_options(ff-gpu-gl-string-payload-contract-tests PRIVATE /W4)
else()
  target_compile_options(ff-gpu-gl-string-payload-contract-tests PRIVATE -Wall -Wextra -Wpedantic)
endif()
add_test(NAME ff-gpu-gl-string-payload-contract
  COMMAND ff-gpu-gl-string-payload-contract-tests)

 
add_executable(ff-gpu-gl-uniform-payload-contract-tests
  gl_uniform_payload_contract_tests.c
  ../../../hw/express-gpu/express_gpu_gl_uniform_payload.c)
target_include_directories(ff-gpu-gl-uniform-payload-contract-tests PRIVATE
  "${CMAKE_CURRENT_SOURCE_DIR}/../../../include")
target_compile_features(ff-gpu-gl-uniform-payload-contract-tests PRIVATE c_std_99)
if(MSVC)
  target_compile_options(ff-gpu-gl-uniform-payload-contract-tests PRIVATE /W4)
else()
  target_compile_options(ff-gpu-gl-uniform-payload-contract-tests PRIVATE -Wall -Wextra -Wpedantic)
endif()
add_test(NAME ff-gpu-gl-uniform-payload-contract
  COMMAND ff-gpu-gl-uniform-payload-contract-tests)

 
add_executable(ff-gpu-gl-query-output-contract-tests
  gl_query_output_contract_tests.c
  ../../../hw/express-gpu/express_gpu_gl_query_output.c
  ../../../hw/express-gpu/express_gpu_gl_uniform_payload.c)
target_include_directories(ff-gpu-gl-query-output-contract-tests PRIVATE
  "${CMAKE_CURRENT_SOURCE_DIR}/../../../include")
target_compile_features(ff-gpu-gl-query-output-contract-tests PRIVATE c_std_99)
if(MSVC)
  target_compile_options(ff-gpu-gl-query-output-contract-tests PRIVATE /W4)
else()
  target_compile_options(ff-gpu-gl-query-output-contract-tests PRIVATE -Wall -Wextra -Wpedantic)
endif()
add_test(NAME ff-gpu-gl-query-output-contract
  COMMAND ff-gpu-gl-query-output-contract-tests)

add_executable(ff-gpu-gl-fixed-query-contract-tests
  gl_fixed_query_contract_tests.c
  ../../../hw/express-gpu/express_gpu_gl_uniform_payload.c
  ../../../hw/express-gpu/express_gpu_gl_fixed_query.c)
target_include_directories(ff-gpu-gl-fixed-query-contract-tests PRIVATE
  "${CMAKE_CURRENT_SOURCE_DIR}/../../../include")
target_compile_features(ff-gpu-gl-fixed-query-contract-tests PRIVATE c_std_99)
if(MSVC)
  target_compile_options(ff-gpu-gl-fixed-query-contract-tests PRIVATE /W4)
else()
  target_compile_options(ff-gpu-gl-fixed-query-contract-tests PRIVATE -Wall -Wextra -Wpedantic)
endif()
add_test(NAME ff-gpu-gl-fixed-query-contract
  COMMAND ff-gpu-gl-fixed-query-contract-tests)


add_executable(ff-gpu-gl-draw-tex-payload-contract-tests
  gl_draw_tex_payload_contract_tests.c
  ../../../hw/express-gpu/express_gpu_gl_draw_tex_payload.c)
target_include_directories(ff-gpu-gl-draw-tex-payload-contract-tests PRIVATE
  "${CMAKE_CURRENT_SOURCE_DIR}/../../../include")
target_compile_features(ff-gpu-gl-draw-tex-payload-contract-tests PRIVATE c_std_99)
if(MSVC)
  target_compile_options(ff-gpu-gl-draw-tex-payload-contract-tests PRIVATE /W4)
else()
  target_compile_options(ff-gpu-gl-draw-tex-payload-contract-tests PRIVATE -Wall -Wextra -Wpedantic)
endif()
add_test(NAME ff-gpu-gl-draw-tex-payload-contract
  COMMAND ff-gpu-gl-draw-tex-payload-contract-tests)

add_executable(ff-gpu-gl-flush-mapped-range-payload-contract-tests
  gl_flush_mapped_range_payload_contract_tests.c
  ../../../hw/express-gpu/express_gpu_gl_flush_mapped_range_payload.c)
target_include_directories(ff-gpu-gl-flush-mapped-range-payload-contract-tests PRIVATE
  "${CMAKE_CURRENT_SOURCE_DIR}/../../../include")
target_compile_features(ff-gpu-gl-flush-mapped-range-payload-contract-tests PRIVATE c_std_99)
if(MSVC)
  target_compile_options(ff-gpu-gl-flush-mapped-range-payload-contract-tests PRIVATE /W4)
else()
  target_compile_options(ff-gpu-gl-flush-mapped-range-payload-contract-tests PRIVATE -Wall -Wextra -Wpedantic)
endif()
add_test(NAME ff-gpu-gl-flush-mapped-range-payload-contract
  COMMAND ff-gpu-gl-flush-mapped-range-payload-contract-tests)

add_executable(ff-gpu-gl-unmap-buffer-payload-contract-tests
  gl_unmap_buffer_payload_contract_tests.c
  ../../../hw/express-gpu/express_gpu_gl_unmap_buffer_payload.c)
target_include_directories(ff-gpu-gl-unmap-buffer-payload-contract-tests PRIVATE
  "${CMAKE_CURRENT_SOURCE_DIR}/../../../include")
target_compile_features(ff-gpu-gl-unmap-buffer-payload-contract-tests PRIVATE c_std_99)
if(MSVC)
  target_compile_options(ff-gpu-gl-unmap-buffer-payload-contract-tests PRIVATE /W4)
else()
  target_compile_options(ff-gpu-gl-unmap-buffer-payload-contract-tests PRIVATE -Wall -Wextra -Wpedantic)
endif()
add_test(NAME ff-gpu-gl-unmap-buffer-payload-contract
  COMMAND ff-gpu-gl-unmap-buffer-payload-contract-tests)

add_executable(ff-gpu-gl-map-buffer-range-payload-contract-tests
  gl_map_buffer_range_payload_contract_tests.c
  ../../../hw/express-gpu/express_gpu_gl_map_buffer_range_payload.c)
target_include_directories(ff-gpu-gl-map-buffer-range-payload-contract-tests PRIVATE
  "${CMAKE_CURRENT_SOURCE_DIR}/../../../include")
target_compile_features(ff-gpu-gl-map-buffer-range-payload-contract-tests PRIVATE c_std_99)
if(MSVC)
  target_compile_options(ff-gpu-gl-map-buffer-range-payload-contract-tests PRIVATE /W4)
else()
  target_compile_options(ff-gpu-gl-map-buffer-range-payload-contract-tests PRIVATE -Wall -Wextra -Wpedantic)
endif()
add_test(NAME ff-gpu-gl-map-buffer-range-payload-contract
  COMMAND ff-gpu-gl-map-buffer-range-payload-contract-tests)

add_executable(ff-gpu-gl-buffer-data-payload-contract-tests
  gl_buffer_data_payload_contract_tests.c
  ../../../hw/express-gpu/express_gpu_gl_buffer_data_payload.c)
target_include_directories(ff-gpu-gl-buffer-data-payload-contract-tests PRIVATE
  "${CMAKE_CURRENT_SOURCE_DIR}/../../../include")
target_compile_features(ff-gpu-gl-buffer-data-payload-contract-tests PRIVATE c_std_99)
if(MSVC)
  target_compile_options(ff-gpu-gl-buffer-data-payload-contract-tests PRIVATE /W4)
else()
  target_compile_options(ff-gpu-gl-buffer-data-payload-contract-tests PRIVATE -Wall -Wextra -Wpedantic)
endif()
add_test(NAME ff-gpu-gl-buffer-data-payload-contract
  COMMAND ff-gpu-gl-buffer-data-payload-contract-tests)

add_executable(ff-gpu-gl-buffer-sub-data-payload-contract-tests
  gl_buffer_sub_data_payload_contract_tests.c
  ../../../hw/express-gpu/express_gpu_gl_buffer_sub_data_payload.c)
target_include_directories(ff-gpu-gl-buffer-sub-data-payload-contract-tests PRIVATE
  "${CMAKE_CURRENT_SOURCE_DIR}/../../../include")
target_compile_features(ff-gpu-gl-buffer-sub-data-payload-contract-tests PRIVATE c_std_99)
if(MSVC)
  target_compile_options(ff-gpu-gl-buffer-sub-data-payload-contract-tests PRIVATE /W4)
else()
  target_compile_options(ff-gpu-gl-buffer-sub-data-payload-contract-tests PRIVATE -Wall -Wextra -Wpedantic)
endif()
add_test(NAME ff-gpu-gl-buffer-sub-data-payload-contract
  COMMAND ff-gpu-gl-buffer-sub-data-payload-contract-tests)

add_executable(ff-gpu-gl-compressed-tex-image-2d-payload-contract-tests
  gl_compressed_tex_image_2d_payload_contract_tests.c
  ../../../hw/express-gpu/express_gpu_gl_compressed_tex_image_2d_payload.c)
target_include_directories(ff-gpu-gl-compressed-tex-image-2d-payload-contract-tests PRIVATE
  "${CMAKE_CURRENT_SOURCE_DIR}/../../../include")
target_compile_features(ff-gpu-gl-compressed-tex-image-2d-payload-contract-tests PRIVATE c_std_99)
if(MSVC)
  target_compile_options(ff-gpu-gl-compressed-tex-image-2d-payload-contract-tests PRIVATE /W4)
else()
  target_compile_options(ff-gpu-gl-compressed-tex-image-2d-payload-contract-tests PRIVATE -Wall -Wextra -Wpedantic)
endif()
add_test(NAME ff-gpu-gl-compressed-tex-image-2d-payload-contract
  COMMAND ff-gpu-gl-compressed-tex-image-2d-payload-contract-tests)

add_executable(ff-gpu-gl-compressed-tex-sub-image-2d-payload-contract-tests
  gl_compressed_tex_sub_image_2d_payload_contract_tests.c
  ../../../hw/express-gpu/express_gpu_gl_compressed_tex_sub_image_2d_payload.c)
target_include_directories(ff-gpu-gl-compressed-tex-sub-image-2d-payload-contract-tests PRIVATE
  "${CMAKE_CURRENT_SOURCE_DIR}/../../../include")
target_compile_features(ff-gpu-gl-compressed-tex-sub-image-2d-payload-contract-tests PRIVATE c_std_99)
if(MSVC)
  target_compile_options(ff-gpu-gl-compressed-tex-sub-image-2d-payload-contract-tests PRIVATE /W4)
else()
  target_compile_options(ff-gpu-gl-compressed-tex-sub-image-2d-payload-contract-tests PRIVATE -Wall -Wextra -Wpedantic)
endif()
add_test(NAME ff-gpu-gl-compressed-tex-sub-image-2d-payload-contract
  COMMAND ff-gpu-gl-compressed-tex-sub-image-2d-payload-contract-tests)

add_executable(ff-gpu-gl-compressed-tex-image-3d-payload-contract-tests
  gl_compressed_tex_image_3d_payload_contract_tests.c
  ../../../hw/express-gpu/express_gpu_gl_compressed_tex_image_3d_payload.c)
target_include_directories(ff-gpu-gl-compressed-tex-image-3d-payload-contract-tests PRIVATE
  "${CMAKE_CURRENT_SOURCE_DIR}/../../../include")
target_compile_features(ff-gpu-gl-compressed-tex-image-3d-payload-contract-tests PRIVATE c_std_99)
if(MSVC)
  target_compile_options(ff-gpu-gl-compressed-tex-image-3d-payload-contract-tests PRIVATE /W4)
else()
  target_compile_options(ff-gpu-gl-compressed-tex-image-3d-payload-contract-tests PRIVATE -Wall -Wextra -Wpedantic)
endif()
add_test(NAME ff-gpu-gl-compressed-tex-image-3d-payload-contract
  COMMAND ff-gpu-gl-compressed-tex-image-3d-payload-contract-tests)

add_executable(ff-gpu-gl-compressed-tex-sub-image-3d-payload-contract-tests
  gl_compressed_tex_sub_image_3d_payload_contract_tests.c
  ../../../hw/express-gpu/express_gpu_gl_compressed_tex_sub_image_3d_payload.c)
target_include_directories(ff-gpu-gl-compressed-tex-sub-image-3d-payload-contract-tests PRIVATE
  "${CMAKE_CURRENT_SOURCE_DIR}/../../../include")
target_compile_features(ff-gpu-gl-compressed-tex-sub-image-3d-payload-contract-tests PRIVATE c_std_99)
if(MSVC)
  target_compile_options(ff-gpu-gl-compressed-tex-sub-image-3d-payload-contract-tests PRIVATE /W4)
else()
  target_compile_options(ff-gpu-gl-compressed-tex-sub-image-3d-payload-contract-tests PRIVATE -Wall -Wextra -Wpedantic)
endif()
add_test(NAME ff-gpu-gl-compressed-tex-sub-image-3d-payload-contract
  COMMAND ff-gpu-gl-compressed-tex-sub-image-3d-payload-contract-tests)

add_executable(ff-gpu-gl-tex-image-2d-payload-contract-tests
  gl_tex_image_2d_payload_contract_tests.c
  ../../../hw/express-gpu/express_gpu_gl_tex_image_2d_payload.c)
target_include_directories(ff-gpu-gl-tex-image-2d-payload-contract-tests PRIVATE
  "${CMAKE_CURRENT_SOURCE_DIR}/../../../include")
target_compile_features(ff-gpu-gl-tex-image-2d-payload-contract-tests PRIVATE c_std_99)
if(MSVC)
  target_compile_options(ff-gpu-gl-tex-image-2d-payload-contract-tests PRIVATE /W4)
else()
  target_compile_options(ff-gpu-gl-tex-image-2d-payload-contract-tests PRIVATE -Wall -Wextra -Wpedantic)
endif()
add_test(NAME ff-gpu-gl-tex-image-2d-payload-contract
  COMMAND ff-gpu-gl-tex-image-2d-payload-contract-tests)

add_executable(ff-gpu-gl-tex-image-3d-payload-contract-tests
  gl_tex_image_3d_payload_contract_tests.c
  ../../../hw/express-gpu/express_gpu_gl_tex_image_3d_payload.c)
target_include_directories(ff-gpu-gl-tex-image-3d-payload-contract-tests PRIVATE
  "${CMAKE_CURRENT_SOURCE_DIR}/../../../include")
target_compile_features(ff-gpu-gl-tex-image-3d-payload-contract-tests PRIVATE c_std_99)
if(MSVC)
  target_compile_options(ff-gpu-gl-tex-image-3d-payload-contract-tests PRIVATE /W4)
else()
  target_compile_options(ff-gpu-gl-tex-image-3d-payload-contract-tests PRIVATE -Wall -Wextra -Wpedantic)
endif()
add_test(NAME ff-gpu-gl-tex-image-3d-payload-contract
  COMMAND ff-gpu-gl-tex-image-3d-payload-contract-tests)

add_executable(ff-gpu-gl-tex-sub-image-2d-payload-contract-tests
  gl_tex_sub_image_2d_payload_contract_tests.c
  ../../../hw/express-gpu/express_gpu_gl_tex_sub_image_2d_payload.c)
target_include_directories(ff-gpu-gl-tex-sub-image-2d-payload-contract-tests PRIVATE
  "${CMAKE_CURRENT_SOURCE_DIR}/../../../include")
target_compile_features(ff-gpu-gl-tex-sub-image-2d-payload-contract-tests PRIVATE c_std_99)
if(MSVC)
  target_compile_options(ff-gpu-gl-tex-sub-image-2d-payload-contract-tests PRIVATE /W4)
else()
  target_compile_options(ff-gpu-gl-tex-sub-image-2d-payload-contract-tests PRIVATE -Wall -Wextra -Wpedantic)
endif()
add_test(NAME ff-gpu-gl-tex-sub-image-2d-payload-contract
  COMMAND ff-gpu-gl-tex-sub-image-2d-payload-contract-tests)

add_executable(ff-gpu-gl-tex-sub-image-3d-payload-contract-tests
  gl_tex_sub_image_3d_payload_contract_tests.c
  ../../../hw/express-gpu/express_gpu_gl_tex_sub_image_3d_payload.c)
target_include_directories(ff-gpu-gl-tex-sub-image-3d-payload-contract-tests PRIVATE
  "${CMAKE_CURRENT_SOURCE_DIR}/../../../include")
target_compile_features(ff-gpu-gl-tex-sub-image-3d-payload-contract-tests PRIVATE c_std_99)
if(MSVC)
  target_compile_options(ff-gpu-gl-tex-sub-image-3d-payload-contract-tests PRIVATE /W4)
else()
  target_compile_options(ff-gpu-gl-tex-sub-image-3d-payload-contract-tests PRIVATE -Wall -Wextra -Wpedantic)
endif()
add_test(NAME ff-gpu-gl-tex-sub-image-3d-payload-contract
  COMMAND ff-gpu-gl-tex-sub-image-3d-payload-contract-tests)

add_executable(ff-gpu-gl-printf-payload-contract-tests
  gl_printf_payload_contract_tests.c
  ../../../hw/express-gpu/express_gpu_gl_printf_payload.c)
target_include_directories(ff-gpu-gl-printf-payload-contract-tests PRIVATE
  "${CMAKE_CURRENT_SOURCE_DIR}/../../../include")
target_compile_features(ff-gpu-gl-printf-payload-contract-tests PRIVATE c_std_99)
if(MSVC)
  target_compile_options(ff-gpu-gl-printf-payload-contract-tests PRIVATE /W4)
else()
  target_compile_options(ff-gpu-gl-printf-payload-contract-tests PRIVATE -Wall -Wextra -Wpedantic)
endif()
add_test(NAME ff-gpu-gl-printf-payload-contract
  COMMAND ff-gpu-gl-printf-payload-contract-tests)

add_executable(ff-gpu-gl-bind-egl-image-payload-contract-tests
  gl_bind_egl_image_payload_contract_tests.c
  ../../../hw/express-gpu/express_gpu_gl_bind_egl_image_payload.c)
target_include_directories(ff-gpu-gl-bind-egl-image-payload-contract-tests PRIVATE
  "${CMAKE_CURRENT_SOURCE_DIR}/../../../include")
target_compile_features(ff-gpu-gl-bind-egl-image-payload-contract-tests PRIVATE c_std_99)
if(MSVC)
  target_compile_options(ff-gpu-gl-bind-egl-image-payload-contract-tests PRIVATE /W4)
else()
  target_compile_options(ff-gpu-gl-bind-egl-image-payload-contract-tests PRIVATE -Wall -Wextra -Wpedantic)
endif()
add_test(NAME ff-gpu-gl-bind-egl-image-payload-contract
  COMMAND ff-gpu-gl-bind-egl-image-payload-contract-tests)

add_executable(ff-gpu-gl-graphic-buffer-data-payload-contract-tests
  gl_graphic_buffer_data_payload_contract_tests.c
  ../../../hw/express-gpu/express_gpu_gl_graphic_buffer_data_payload.c)
target_include_directories(ff-gpu-gl-graphic-buffer-data-payload-contract-tests PRIVATE
  "${CMAKE_CURRENT_SOURCE_DIR}/../../../include")
target_compile_features(ff-gpu-gl-graphic-buffer-data-payload-contract-tests PRIVATE c_std_99)
if(MSVC)
  target_compile_options(ff-gpu-gl-graphic-buffer-data-payload-contract-tests PRIVATE /W4)
else()
  target_compile_options(ff-gpu-gl-graphic-buffer-data-payload-contract-tests PRIVATE -Wall -Wextra -Wpedantic)
endif()
add_test(NAME ff-gpu-gl-graphic-buffer-data-payload-contract
  COMMAND ff-gpu-gl-graphic-buffer-data-payload-contract-tests)

add_executable(ff-gpu-gl-read-graphic-buffer-payload-contract-tests
  gl_read_graphic_buffer_payload_contract_tests.c
  ../../../hw/express-gpu/express_gpu_gl_graphic_buffer_data_payload.c)
target_include_directories(ff-gpu-gl-read-graphic-buffer-payload-contract-tests PRIVATE
  "${CMAKE_CURRENT_SOURCE_DIR}/../../../include")
target_compile_features(ff-gpu-gl-read-graphic-buffer-payload-contract-tests PRIVATE c_std_99)
if(MSVC)
  target_compile_options(ff-gpu-gl-read-graphic-buffer-payload-contract-tests PRIVATE /W4)
else()
  target_compile_options(ff-gpu-gl-read-graphic-buffer-payload-contract-tests PRIVATE -Wall -Wextra -Wpedantic)
endif()
add_test(NAME ff-gpu-gl-read-graphic-buffer-payload-contract
  COMMAND ff-gpu-gl-read-graphic-buffer-payload-contract-tests)

add_executable(ff-gpu-gl-static-values-payload-contract-tests
  gl_static_values_payload_contract_tests.c
  ../../../hw/express-gpu/express_gpu_gl_static_values_payload.c)
target_include_directories(ff-gpu-gl-static-values-payload-contract-tests PRIVATE
  "${CMAKE_CURRENT_SOURCE_DIR}/../../../include")
target_compile_features(ff-gpu-gl-static-values-payload-contract-tests PRIVATE c_std_99)
if(MSVC)
  target_compile_options(ff-gpu-gl-static-values-payload-contract-tests PRIVATE /W4)
else()
  target_compile_options(ff-gpu-gl-static-values-payload-contract-tests PRIVATE -Wall -Wextra -Wpedantic)
endif()
add_test(NAME ff-gpu-gl-static-values-payload-contract
  COMMAND ff-gpu-gl-static-values-payload-contract-tests)

add_executable(ff-gpu-gl-program-data-payload-contract-tests
  gl_program_data_payload_contract_tests.c
  ../../../hw/express-gpu/express_gpu_gl_program_data_payload.c)
target_include_directories(ff-gpu-gl-program-data-payload-contract-tests PRIVATE
  "${CMAKE_CURRENT_SOURCE_DIR}/../../../include")
target_compile_features(ff-gpu-gl-program-data-payload-contract-tests PRIVATE c_std_99)
if(MSVC)
  target_compile_options(ff-gpu-gl-program-data-payload-contract-tests PRIVATE /W4)
else()
  target_compile_options(ff-gpu-gl-program-data-payload-contract-tests PRIVATE -Wall -Wextra -Wpedantic)
endif()
add_test(NAME ff-gpu-gl-program-data-payload-contract
  COMMAND ff-gpu-gl-program-data-payload-contract-tests)

add_executable(ff-gpu-gl-program-data-snapshot-contract-tests
  gl_program_data_snapshot_contract_tests.c
  ../../../hw/express-gpu/express_gpu_gl_program_data_snapshot.c)
target_include_directories(ff-gpu-gl-program-data-snapshot-contract-tests PRIVATE
  "${CMAKE_CURRENT_SOURCE_DIR}/../../../include")
target_compile_features(ff-gpu-gl-program-data-snapshot-contract-tests PRIVATE c_std_99)
if(MSVC)
  target_compile_options(ff-gpu-gl-program-data-snapshot-contract-tests PRIVATE /W4)
else()
  target_compile_options(ff-gpu-gl-program-data-snapshot-contract-tests PRIVATE -Wall -Wextra -Wpedantic)
endif()
add_test(NAME ff-gpu-gl-program-data-snapshot-contract
  COMMAND ff-gpu-gl-program-data-snapshot-contract-tests)

add_executable(ff-gpu-gl-bind-image-texture-payload-contract-tests
  gl_bind_image_texture_payload_contract_tests.c
  ../../../hw/express-gpu/express_gpu_gl_bind_image_texture_payload.c)
target_include_directories(ff-gpu-gl-bind-image-texture-payload-contract-tests PRIVATE
  "${CMAKE_CURRENT_SOURCE_DIR}/../../../include")
target_compile_features(ff-gpu-gl-bind-image-texture-payload-contract-tests PRIVATE c_std_99)
if(MSVC)
  target_compile_options(ff-gpu-gl-bind-image-texture-payload-contract-tests PRIVATE /W4)
else()
  target_compile_options(ff-gpu-gl-bind-image-texture-payload-contract-tests PRIVATE -Wall -Wextra -Wpedantic)
endif()
add_test(NAME ff-gpu-gl-bind-image-texture-payload-contract
  COMMAND ff-gpu-gl-bind-image-texture-payload-contract-tests)

add_executable(ff-gpu-gl-dispatch-compute-payload-contract-tests
  gl_dispatch_compute_payload_contract_tests.c
  ../../../hw/express-gpu/express_gpu_gl_dispatch_compute_payload.c)
target_include_directories(ff-gpu-gl-dispatch-compute-payload-contract-tests PRIVATE
  "${CMAKE_CURRENT_SOURCE_DIR}/../../../include")
target_compile_features(ff-gpu-gl-dispatch-compute-payload-contract-tests PRIVATE c_std_99)
if(MSVC)
  target_compile_options(ff-gpu-gl-dispatch-compute-payload-contract-tests PRIVATE /W4)
else()
  target_compile_options(ff-gpu-gl-dispatch-compute-payload-contract-tests PRIVATE -Wall -Wextra -Wpedantic)
endif()
add_test(NAME ff-gpu-gl-dispatch-compute-payload-contract
  COMMAND ff-gpu-gl-dispatch-compute-payload-contract-tests)

add_executable(ff-gpu-gl-dispatch-compute-indirect-payload-contract-tests
  gl_dispatch_compute_indirect_payload_contract_tests.c
  ../../../hw/express-gpu/express_gpu_gl_dispatch_compute_indirect_payload.c)
target_include_directories(ff-gpu-gl-dispatch-compute-indirect-payload-contract-tests PRIVATE
  "${CMAKE_CURRENT_SOURCE_DIR}/../../../include")
target_compile_features(ff-gpu-gl-dispatch-compute-indirect-payload-contract-tests PRIVATE c_std_99)
if(MSVC)
  target_compile_options(ff-gpu-gl-dispatch-compute-indirect-payload-contract-tests PRIVATE /W4)
else()
  target_compile_options(ff-gpu-gl-dispatch-compute-indirect-payload-contract-tests PRIVATE -Wall -Wextra -Wpedantic)
endif()
add_test(NAME ff-gpu-gl-dispatch-compute-indirect-payload-contract
  COMMAND ff-gpu-gl-dispatch-compute-indirect-payload-contract-tests)

add_executable(ff-gpu-gl-tex-buffer-payload-contract-tests
  gl_tex_buffer_payload_contract_tests.c
  ../../../hw/express-gpu/express_gpu_gl_tex_buffer_payload.c)
target_include_directories(ff-gpu-gl-tex-buffer-payload-contract-tests PRIVATE
  "${CMAKE_CURRENT_SOURCE_DIR}/../../../include")
target_compile_features(ff-gpu-gl-tex-buffer-payload-contract-tests PRIVATE c_std_99)
if(MSVC)
  target_compile_options(ff-gpu-gl-tex-buffer-payload-contract-tests PRIVATE /W4)
else()
  target_compile_options(ff-gpu-gl-tex-buffer-payload-contract-tests PRIVATE -Wall -Wextra -Wpedantic)
endif()
add_test(NAME ff-gpu-gl-tex-buffer-payload-contract
  COMMAND ff-gpu-gl-tex-buffer-payload-contract-tests)
add_executable(ff-gpu-gl-tex-buffer-range-payload-contract-tests
  gl_tex_buffer_range_payload_contract_tests.c
  ../../../hw/express-gpu/express_gpu_gl_tex_buffer_range_payload.c)
target_include_directories(ff-gpu-gl-tex-buffer-range-payload-contract-tests PRIVATE
  "${CMAKE_CURRENT_SOURCE_DIR}/../../../include")
target_compile_features(ff-gpu-gl-tex-buffer-range-payload-contract-tests PRIVATE c_std_99)
if(MSVC)
  target_compile_options(ff-gpu-gl-tex-buffer-range-payload-contract-tests PRIVATE /W4)
else()
  target_compile_options(ff-gpu-gl-tex-buffer-range-payload-contract-tests PRIVATE -Wall -Wextra -Wpedantic)
endif()
add_test(NAME ff-gpu-gl-tex-buffer-range-payload-contract
  COMMAND ff-gpu-gl-tex-buffer-range-payload-contract-tests)

add_executable(ff-gpu-egl-queue-buffer-payload-contract-tests
  egl_queue_buffer_payload_contract_tests.c
  ../../../hw/express-gpu/express_gpu_egl_queue_buffer_payload.c)
target_include_directories(ff-gpu-egl-queue-buffer-payload-contract-tests PRIVATE
  "${CMAKE_CURRENT_SOURCE_DIR}/../../../include")
target_compile_features(ff-gpu-egl-queue-buffer-payload-contract-tests PRIVATE c_std_99)
if(MSVC)
  target_compile_options(ff-gpu-egl-queue-buffer-payload-contract-tests PRIVATE /W4)
else()
  target_compile_options(ff-gpu-egl-queue-buffer-payload-contract-tests PRIVATE -Wall -Wextra -Wpedantic)
endif()
add_test(NAME ff-gpu-egl-queue-buffer-payload-contract
  COMMAND ff-gpu-egl-queue-buffer-payload-contract-tests)

add_executable(ff-gpu-egl-destroy-image-payload-contract-tests
  egl_destroy_image_payload_contract_tests.c
  ../../../hw/express-gpu/express_gpu_egl_destroy_image_payload.c)
target_include_directories(ff-gpu-egl-destroy-image-payload-contract-tests PRIVATE
  "${CMAKE_CURRENT_SOURCE_DIR}/../../../include")
target_compile_features(ff-gpu-egl-destroy-image-payload-contract-tests PRIVATE c_std_99)
if(MSVC)
  target_compile_options(ff-gpu-egl-destroy-image-payload-contract-tests PRIVATE /W4)
else()
  target_compile_options(ff-gpu-egl-destroy-image-payload-contract-tests PRIVATE -Wall -Wextra -Wpedantic)
endif()
add_test(NAME ff-gpu-egl-destroy-image-payload-contract
  COMMAND ff-gpu-egl-destroy-image-payload-contract-tests)

add_executable(ff-gpu-egl-destroy-sync-payload-contract-tests
  egl_destroy_sync_payload_contract_tests.c
  ../../../hw/express-gpu/express_gpu_egl_destroy_sync_payload.c)
target_include_directories(ff-gpu-egl-destroy-sync-payload-contract-tests PRIVATE
  "${CMAKE_CURRENT_SOURCE_DIR}/../../../include")
target_compile_features(ff-gpu-egl-destroy-sync-payload-contract-tests PRIVATE c_std_99)
if(MSVC)
  target_compile_options(ff-gpu-egl-destroy-sync-payload-contract-tests PRIVATE /W4)
else()
  target_compile_options(ff-gpu-egl-destroy-sync-payload-contract-tests PRIVATE -Wall -Wextra -Wpedantic)
endif()
add_test(NAME ff-gpu-egl-destroy-sync-payload-contract
  COMMAND ff-gpu-egl-destroy-sync-payload-contract-tests)

add_executable(ff-gpu-egl-wait-sync-payload-contract-tests
  egl_wait_sync_payload_contract_tests.c
  ../../../hw/express-gpu/express_gpu_egl_wait_sync_payload.c)
target_include_directories(ff-gpu-egl-wait-sync-payload-contract-tests PRIVATE
  "${CMAKE_CURRENT_SOURCE_DIR}/../../../include")
target_compile_features(ff-gpu-egl-wait-sync-payload-contract-tests PRIVATE c_std_99)
if(MSVC)
  target_compile_options(ff-gpu-egl-wait-sync-payload-contract-tests PRIVATE /W4)
else()
  target_compile_options(ff-gpu-egl-wait-sync-payload-contract-tests PRIVATE -Wall -Wextra -Wpedantic)
endif()
add_test(NAME ff-gpu-egl-wait-sync-payload-contract
  COMMAND ff-gpu-egl-wait-sync-payload-contract-tests)

add_executable(ff-gpu-egl-client-wait-sync-payload-contract-tests
  egl_client_wait_sync_payload_contract_tests.c
  ../../../hw/express-gpu/express_gpu_egl_client_wait_sync_payload.c)
target_include_directories(ff-gpu-egl-client-wait-sync-payload-contract-tests PRIVATE
  "${CMAKE_CURRENT_SOURCE_DIR}/../../../include")
target_compile_features(ff-gpu-egl-client-wait-sync-payload-contract-tests PRIVATE c_std_99)
if(MSVC)
  target_compile_options(ff-gpu-egl-client-wait-sync-payload-contract-tests PRIVATE /W4)
else()
  target_compile_options(ff-gpu-egl-client-wait-sync-payload-contract-tests PRIVATE -Wall -Wextra -Wpedantic)
endif()
add_test(NAME ff-gpu-egl-client-wait-sync-payload-contract
  COMMAND ff-gpu-egl-client-wait-sync-payload-contract-tests)

add_executable(ff-gpu-egl-get-sync-attrib-payload-contract-tests
  egl_get_sync_attrib_payload_contract_tests.c
  ../../../hw/express-gpu/express_gpu_egl_get_sync_attrib_payload.c)
target_include_directories(ff-gpu-egl-get-sync-attrib-payload-contract-tests PRIVATE
  "${CMAKE_CURRENT_SOURCE_DIR}/../../../include")
target_compile_features(ff-gpu-egl-get-sync-attrib-payload-contract-tests PRIVATE c_std_99)
if(MSVC)
  target_compile_options(ff-gpu-egl-get-sync-attrib-payload-contract-tests PRIVATE /W4)
else()
  target_compile_options(ff-gpu-egl-get-sync-attrib-payload-contract-tests PRIVATE -Wall -Wextra -Wpedantic)
endif()
add_test(NAME ff-gpu-egl-get-sync-attrib-payload-contract
  COMMAND ff-gpu-egl-get-sync-attrib-payload-contract-tests)

add_executable(ff-gpu-egl-destroy-context-payload-contract-tests
  egl_destroy_context_payload_contract_tests.c
  ../../../hw/express-gpu/express_gpu_egl_destroy_context_payload.c)
target_include_directories(ff-gpu-egl-destroy-context-payload-contract-tests PRIVATE
  "${CMAKE_CURRENT_SOURCE_DIR}/../../../include")
target_compile_features(ff-gpu-egl-destroy-context-payload-contract-tests PRIVATE c_std_99)
if(MSVC)
  target_compile_options(ff-gpu-egl-destroy-context-payload-contract-tests PRIVATE /W4)
else()
  target_compile_options(ff-gpu-egl-destroy-context-payload-contract-tests PRIVATE -Wall -Wextra -Wpedantic)
endif()
add_test(NAME ff-gpu-egl-destroy-context-payload-contract
  COMMAND ff-gpu-egl-destroy-context-payload-contract-tests)

add_executable(ff-gpu-egl-destroy-surface-payload-contract-tests
  egl_destroy_surface_payload_contract_tests.c
  ../../../hw/express-gpu/express_gpu_egl_destroy_surface_payload.c)
target_include_directories(ff-gpu-egl-destroy-surface-payload-contract-tests PRIVATE
  "${CMAKE_CURRENT_SOURCE_DIR}/../../../include")
target_compile_features(ff-gpu-egl-destroy-surface-payload-contract-tests PRIVATE c_std_99)
if(MSVC)
  target_compile_options(ff-gpu-egl-destroy-surface-payload-contract-tests PRIVATE /W4)
else()
  target_compile_options(ff-gpu-egl-destroy-surface-payload-contract-tests PRIVATE -Wall -Wextra -Wpedantic)
endif()
add_test(NAME ff-gpu-egl-destroy-surface-payload-contract
  COMMAND ff-gpu-egl-destroy-surface-payload-contract-tests)

add_executable(ff-gpu-egl-terminate-payload-contract-tests
  egl_terminate_payload_contract_tests.c
  ../../../hw/express-gpu/express_gpu_egl_terminate_payload.c)
target_include_directories(ff-gpu-egl-terminate-payload-contract-tests PRIVATE
  "${CMAKE_CURRENT_SOURCE_DIR}/../../../include")
target_compile_features(ff-gpu-egl-terminate-payload-contract-tests PRIVATE c_std_99)
if(MSVC)
  target_compile_options(ff-gpu-egl-terminate-payload-contract-tests PRIVATE /W4)
else()
  target_compile_options(ff-gpu-egl-terminate-payload-contract-tests PRIVATE -Wall -Wextra -Wpedantic)
endif()
add_test(NAME ff-gpu-egl-terminate-payload-contract
  COMMAND ff-gpu-egl-terminate-payload-contract-tests)

add_executable(ff-gpu-egl-iam-composer-payload-contract-tests
  egl_iam_composer_payload_contract_tests.c
  ../../../hw/express-gpu/express_gpu_egl_iam_composer_payload.c)
target_include_directories(ff-gpu-egl-iam-composer-payload-contract-tests PRIVATE
  "${CMAKE_CURRENT_SOURCE_DIR}/../../../include")
target_compile_features(ff-gpu-egl-iam-composer-payload-contract-tests PRIVATE c_std_99)
if(MSVC)
  target_compile_options(ff-gpu-egl-iam-composer-payload-contract-tests PRIVATE /W4)
else()
  target_compile_options(ff-gpu-egl-iam-composer-payload-contract-tests PRIVATE -Wall -Wextra -Wpedantic)
endif()
add_test(NAME ff-gpu-egl-iam-composer-payload-contract
  COMMAND ff-gpu-egl-iam-composer-payload-contract-tests)

add_executable(ff-gpu-egl-get-display-payload-contract-tests
  egl_get_display_payload_contract_tests.c
  ../../../hw/express-gpu/express_gpu_egl_get_display_payload.c)
target_include_directories(ff-gpu-egl-get-display-payload-contract-tests PRIVATE
  "${CMAKE_CURRENT_SOURCE_DIR}/../../../include")
target_compile_features(ff-gpu-egl-get-display-payload-contract-tests PRIVATE c_std_99)
if(MSVC)
  target_compile_options(ff-gpu-egl-get-display-payload-contract-tests PRIVATE /W4)
else()
  target_compile_options(ff-gpu-egl-get-display-payload-contract-tests PRIVATE -Wall -Wextra -Wpedantic)
endif()
add_test(NAME ff-gpu-egl-get-display-payload-contract
  COMMAND ff-gpu-egl-get-display-payload-contract-tests)
