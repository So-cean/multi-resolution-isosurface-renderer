add_executable(isoviz_native src/main.cpp)
target_include_directories(isoviz_native PRIVATE include)

target_compile_definitions(isoviz_native PRIVATE
  ISOVIZ_ENABLE_CUDA=$<BOOL:${ISOVIZ_ENABLE_CUDA}>
  ISOVIZ_ENABLE_VULKAN=$<BOOL:${ISOVIZ_ENABLE_VULKAN}>
)

if(ISOVIZ_ENABLE_CUDA)
  enable_language(CUDA)
  message(STATUS "CUDA backend scaffold enabled")
endif()

if(ISOVIZ_ENABLE_VULKAN)
  find_package(Vulkan REQUIRED)
  target_link_libraries(isoviz_native PRIVATE Vulkan::Vulkan)
  message(STATUS "Vulkan backend scaffold enabled")
endif()

