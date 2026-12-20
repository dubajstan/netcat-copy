add_executable(nc main.cpp)
target_link_libraries(nc PRIVATE nc_core nc_warnings)

set_target_properties(nc PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${PROJECT_BINARY_DIR})
