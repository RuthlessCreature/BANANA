add_executable(license_gen license_gen.cpp)

target_include_directories(license_gen PRIVATE ${CMAKE_SOURCE_DIR}/src)

target_link_libraries(license_gen PRIVATE core ${QT_LIBS})
