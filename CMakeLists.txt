cmake_minimum_required(VERSION 3.10)
project(CxxUtils VERSION 1.0.0)

# Set the C++ standard to C++17
set(CMAKE_CXX_STANDARD 17)
# Ensure that the C++ standard is strictly followed
set(CMAKE_CXX_STANDARD_REQUIRED ON)
# Disable compiler-specific extensions
set(CMAKE_CXX_EXTENSIONS OFF)

# Set compiler flags for optimization and warnings
add_compile_options(-O2 -Wall -Wextra -Wno-unused-parameter)

# Specify the source files
add_library(CxxUtils STATIC
    src/periodic_task.cpp
)

# Specify the include directories for the library
target_include_directories(CxxUtils
    PUBLIC ${PROJECT_SOURCE_DIR}/include
    PRIVATE ${PROJECT_SOURCE_DIR}/include/CxxUtils
)

# Link dependent libraries
target_link_libraries(CxxUtils PRIVATE
    pthread
)
