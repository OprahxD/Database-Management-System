cmake_minimum_required(VERSION 3.10)
project(RedisClone VERSION 1.0)

# Specify C++ standard
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED True)

# Add Include directories
include_directories(include)

# Find all source files
file(GLOB SOURCES "src/*.cpp")

# Define the executable
add_executable(redis_clone ${SOURCES})

# Link pthread for threading
find_package(Threads REQUIRED)
target_link_libraries(redis_clone PRIVATE Threads::Threads)
