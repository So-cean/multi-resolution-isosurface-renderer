add_library(isoviz_core
  src/volume.cpp
)
target_include_directories(isoviz_core PUBLIC include)

add_library(isoviz_cpu_renderer
  src/cpu_renderer.cpp
)
target_include_directories(isoviz_cpu_renderer PUBLIC include)
target_link_libraries(isoviz_cpu_renderer PUBLIC isoviz_core)
find_package(OpenMP QUIET)
if(OpenMP_CXX_FOUND)
  target_link_libraries(isoviz_cpu_renderer PRIVATE OpenMP::OpenMP_CXX)
endif()

add_executable(isoviz_cpu_render src/cpu_render_main.cpp)
target_link_libraries(isoviz_cpu_render PRIVATE isoviz_cpu_renderer)

add_executable(isoviz_native src/main.cpp)
target_link_libraries(isoviz_native PRIVATE isoviz_core)

add_executable(isoviz_volume_tool src/volume_tool.cpp)
target_link_libraries(isoviz_volume_tool PRIVATE isoviz_core)

target_compile_definitions(isoviz_native PRIVATE
  ISOVIZ_ENABLE_CUDA=$<BOOL:${ISOVIZ_ENABLE_CUDA}>
)

if(ISOVIZ_ENABLE_CUDA)
  enable_language(CUDA)
  target_sources(isoviz_native PRIVATE cuda/volume_cuda.cu)
  set_target_properties(isoviz_native PROPERTIES CUDA_ARCHITECTURES native CUDA_STANDARD 20)
  message(STATUS "CUDA volume backend enabled")
endif()

if(BUILD_TESTING)
  add_executable(isoviz_core_tests tests/volume_test.cpp)
  target_link_libraries(isoviz_core_tests PRIVATE isoviz_core)
  add_test(NAME isoviz_core_tests COMMAND isoviz_core_tests)
  add_executable(isoviz_cpu_renderer_tests tests/cpu_renderer_test.cpp)
  target_link_libraries(isoviz_cpu_renderer_tests PRIVATE isoviz_cpu_renderer)
  add_test(NAME isoviz_cpu_renderer_tests COMMAND isoviz_cpu_renderer_tests)
  add_test(
    NAME isoviz_generate_ivol
    COMMAND isoviz_volume_tool generate ${CMAKE_CURRENT_BINARY_DIR}/generated-test.ivol 16
  )
endif()
