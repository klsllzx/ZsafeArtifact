cmake_minimum_required(VERSION 3.10)
project(AAGParserProject)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_FLAGS "-march=native -O3 -g -pthread -Wall -Wextra")

include_directories(include)
file(GLOB SRC_FILES "src/*.cpp")  # Includes all .cpp files in src/
add_executable(aag_parser ${SRC_FILES})
target_link_libraries(aag_parser PUBLIC crypto emp-zk emp-tool ssl ntl)