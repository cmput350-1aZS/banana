# Copy of platformer/CMakeLists.txt with the target named "store", because ${PROJECT_NAME} is
# "platformer" and two programs can't share one name.
add_executable(store main.cpp)

target_include_directories(store PUBLIC ${CMAKE_SOURCE_DIR}/engine)
target_compile_features(store PRIVATE cxx_std_20)
target_link_libraries(store PRIVATE ECS)
enable_warnings(store)
