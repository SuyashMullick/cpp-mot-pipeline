cmake_minimum_required(VERSION 3.15)
project(cpp-mot-pipeline VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Options
option(USE_ONNXRUNTIME "Use ONNX Runtime backend" OFF)
option(BUILD_TESTS "Build unit tests" ON)

# Find OpenCV
find_package(OpenCV 4 REQUIRED)
message(STATUS "OpenCV library status:")
message(STATUS "    version: ${OpenCV_VERSION}")
message(STATUS "    libraries: ${OpenCV_LIBS}")
message(STATUS "    include path: ${OpenCV_INCLUDE_DIRS}")

# CLI11 for argument parsing (FetchContent)
include(FetchContent)
FetchContent_Declare(
  cli11
  GIT_REPOSITORY https://github.com/CLIUtils/CLI11.git
  GIT_TAG        v2.3.2
)
FetchContent_MakeAvailable(cli11)

# Include directories
include_directories(${CMAKE_SOURCE_DIR}/include)

# Subdirectories
add_subdirectory(src)
add_subdirectory(apps)

if(BUILD_TESTS)
  enable_testing()
  add_subdirectory(tests)
endif()
