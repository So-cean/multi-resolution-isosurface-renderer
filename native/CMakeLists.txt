add_library(isoviz_core
  src/volume.cpp
)
target_include_directories(isoviz_core PUBLIC include)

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
  add_test(
    NAME isoviz_generate_ivol
    COMMAND isoviz_volume_tool generate ${CMAKE_CURRENT_BINARY_DIR}/generated-test.ivol 16
  )
endif()
