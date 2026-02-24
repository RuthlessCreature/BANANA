add_library(sample_plugin SHARED
  plugin.cpp
)

target_include_directories(sample_plugin PRIVATE ${CMAKE_SOURCE_DIR}/src)

target_link_libraries(sample_plugin PRIVATE core)

set_target_properties(sample_plugin PROPERTIES OUTPUT_NAME "sample_plugin")
