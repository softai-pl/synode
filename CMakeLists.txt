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
  protocol/src/simulated_quic.cpp
)
target_include_directories(synode_protocol
  PUBLIC protocol/include
  PRIVATE protocol/src
)

add_library(synode_cli
  cli/src/args.cpp
  cli/src/quic_endpoint.cpp
  cli/src/mesh_catalog.cpp
  cli/src/enterprise_profile.cpp
  cli/src/init_command.cpp
  cli/src/up_command.cpp
  cli/src/status_command.cpp
  cli/src/command_catalog.cpp
)
target_include_directories(synode_cli
  PUBLIC cli/include
  PRIVATE cli/src
)
target_link_libraries(synode_cli PUBLIC synode_protocol)

add_executable(synode cli/src/main.cpp)
target_link_libraries(synode PRIVATE synode_cli)

enable_testing()
add_executable(frame_roundtrip protocol/tests/frame_roundtrip.cpp)
target_link_libraries(frame_roundtrip PRIVATE synode_protocol)
add_test(NAME frame_roundtrip COMMAND frame_roundtrip)

add_executable(transport_exchange protocol/tests/transport_exchange.cpp)
target_link_libraries(transport_exchange PRIVATE synode_protocol)
add_test(NAME transport_exchange COMMAND transport_exchange)

add_executable(cli_commands cli/tests/commands.cpp)
target_link_libraries(cli_commands PRIVATE synode_cli)
add_test(NAME cli_commands COMMAND cli_commands)
