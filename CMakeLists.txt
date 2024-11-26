cmake_minimum_required(VERSION 3.10)
project(CxxUtils VERSION 1.0.0)

# Set the C++ standard to C++17
set(CMAKE_CXX_STANDARD 17)
# Ensure that the C++ standard is strictly followed
set(CMAKE_CXX_STANDARD_REQUIRED ON)
# Disable compiler-specific extensions
set(CMAKE_CXX_EXTENSIONS OFF)

# Options to control using coloured logger output
option(CXX_UTILS_LOGGER_USE_COLORS "Enable coloured logger output" ON)

# Options to control stacktrace module features
option(CXX_UTILS_USE_LIBDL "Enable use of libdl" OFF)
option(CXX_UTILS_USE_BACKTRACE_SYMBOLS "Enable use of backtrace_symbols" ON)
option(CXX_UTILS_USE_SYMBOLS_DEMANGLING "Enable symbols demangling" ON)

# Set compiler flags for optimization and warnings
add_compile_options(-O2 -Wall -Wextra -Wno-unused-parameter)

# Find required external libraries
if(CXX_UTILS_USE_LIBDL)
    find_library(LDL_LIBRARY dl REQUIRED)
endif()

# Specify the source files
add_library(CxxUtils STATIC
    src/periodic_task.cpp
)

# Specify the include directories for the library
target_include_directories(CxxUtils
    PUBLIC ${PROJECT_SOURCE_DIR}/include
    PRIVATE ${PROJECT_SOURCE_DIR}/include/CxxUtils
)

# Set linker options for targets that link against CxxUtils
# The options specified here will be propagated to any target that links
# with CxxUtils, ensuring that these linker flags are applied globally.
if(CXX_UTILS_USE_BACKTRACE_SYMBOLS)
    target_link_options(CxxUtils INTERFACE -rdynamic)
endif()

# Propagate compile definitions to all targets in CxxUtils
target_compile_definitions(CxxUtils INTERFACE
    $<$<BOOL:${CXX_UTILS_LOGGER_USE_COLORS}>:CXX_UTILS_LOGGER_USE_COLORS>
    $<$<BOOL:${CXX_UTILS_USE_LIBDL}>:CXX_UTILS_USE_LIBDL>
    $<$<BOOL:${CXX_UTILS_USE_BACKTRACE_SYMBOLS}>:CXX_UTILS_USE_BACKTRACE_SYMBOLS>
    $<$<BOOL:${CXX_UTILS_USE_SYMBOLS_DEMANGLING}>:CXX_UTILS_USE_SYMBOLS_DEMANGLING>
)

# Link dependent libraries
target_link_libraries(CxxUtils PRIVATE
    pthread
    $<$<BOOL:${CXX_UTILS_USE_LIBDL}>:${LDL_LIBRARY}>
)
