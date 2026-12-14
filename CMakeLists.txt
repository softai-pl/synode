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
add_library(synode_mesh mesh/src/attachment.cpp)
target_include_directories(synode_mesh PUBLIC mesh/include)
target_link_libraries(synode_mesh PUBLIC synode_protocol)

add_library(synode_core
  core/src/speculative_node.cpp
  core/src/tree_draft.cpp
  core/src/tree_codec.cpp
  core/src/profile_numbers.cpp
  core/src/early_exit.cpp
  core/src/prefill.cpp
  core/src/tree_verifier.cpp
)
target_include_directories(synode_core PUBLIC core/include)
target_link_libraries(synode_core PUBLIC synode_protocol)

add_library(synode_vip vip-agent/src/twin.cpp)
target_include_directories(synode_vip PUBLIC vip-agent/include)
target_link_libraries(synode_vip PUBLIC synode_protocol)

add_library(synode_connectors connectors/src/adapter.cpp)
target_include_directories(synode_connectors PUBLIC connectors/include)
target_link_libraries(synode_connectors PUBLIC synode_protocol)

target_link_libraries(synode_cli PUBLIC synode_protocol synode_mesh)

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

add_executable(speculative_tree core/tests/speculative_tree.cpp)
target_link_libraries(speculative_tree PRIVATE synode_core)
add_test(NAME speculative_tree COMMAND speculative_tree)

add_executable(early_exit core/tests/early_exit.cpp)
target_link_libraries(early_exit PRIVATE synode_core)
add_test(NAME early_exit COMMAND early_exit)

add_executable(user_twin vip-agent/tests/twin.cpp)
target_link_libraries(user_twin PRIVATE synode_vip)
add_test(NAME user_twin COMMAND user_twin)

add_executable(direct_exchange mesh/tests/direct_exchange.cpp)
target_link_libraries(direct_exchange PRIVATE synode_mesh)
add_test(NAME direct_exchange COMMAND direct_exchange)

add_executable(connector_loopback connectors/tests/loopback.cpp)
target_link_libraries(connector_loopback PRIVATE synode_connectors)
add_test(NAME connector_loopback COMMAND connector_loopback)
