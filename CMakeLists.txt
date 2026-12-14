cmake_minimum_required(VERSION 3.16)
project(synode LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(synode_protocol
  protocol/src/frame.cpp
  protocol/src/opcode_catalog.cpp
  protocol/src/intent_distill.cpp
  protocol/src/speculative_tree.cpp
  protocol/src/status_query.cpp
)
target_include_directories(synode_protocol
  PUBLIC protocol/include
  PRIVATE protocol/src
)

enable_testing()
add_executable(frame_roundtrip protocol/tests/frame_roundtrip.cpp)
target_link_libraries(frame_roundtrip PRIVATE synode_protocol)
add_test(NAME frame_roundtrip COMMAND frame_roundtrip)
