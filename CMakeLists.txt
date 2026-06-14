cmake_minimum_required(VERSION 3.10)
project(fsvE)

set(CMAKE_CXX_STANDARD 17)

find_package(raylib REQUIRED)

add_executable(fsvE
    main.cpp
    filesystem.cpp
    metadata.cpp
    fileops.cpp
)

target_link_libraries(fsvE raylib)

# Copy models/ directory to the build directory after each build so that
# ./models/IBM*.glb is always next to the fsvE binary.
# raylib loads assets relative to the working directory (usually build/).
add_custom_command(TARGET fsvE POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_SOURCE_DIR}/models"
        "${CMAKE_BINARY_DIR}/models"
    COMMENT "Copying models/ to build directory"
)
