# The superstore game, built on the shared ECS engine library.
add_executable(store main.cpp)

target_include_directories(store PUBLIC ${CMAKE_SOURCE_DIR}/engine)
target_compile_features(store PRIVATE cxx_std_20)
target_link_libraries(store PRIVATE ECS)
enable_warnings(store)
