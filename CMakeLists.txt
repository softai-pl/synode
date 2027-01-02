cmake_minimum_required(VERSION 3.16)
project(synode LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Threads REQUIRED)
if(APPLE)
  if(EXISTS /opt/homebrew/opt/openssl@3)
    set(OPENSSL_ROOT_DIR /opt/homebrew/opt/openssl@3)
  elseif(EXISTS /usr/local/opt/openssl@3)
    set(OPENSSL_ROOT_DIR /usr/local/opt/openssl@3)
  endif()
endif()
find_package(OpenSSL REQUIRED)
find_program(FLATC_EXECUTABLE flatc)
find_path(FLATBUFFERS_INCLUDE_DIR flatbuffers/flatbuffers.h
  HINTS /opt/homebrew/include /usr/local/include /usr/include)
if(NOT FLATC_EXECUTABLE)
  message(FATAL_ERROR "flatc is required to compile protocol/schema/synaptic.fbs")
endif()
if(NOT FLATBUFFERS_INCLUDE_DIR)
  message(FATAL_ERROR "flatbuffers headers are required")
endif()

set(SYNODE_FBS_OUT ${CMAKE_BINARY_DIR}/generated)
add_custom_command(
  OUTPUT ${SYNODE_FBS_OUT}/synaptic_generated.h
  COMMAND ${CMAKE_COMMAND} -E make_directory ${SYNODE_FBS_OUT}
  COMMAND ${FLATC_EXECUTABLE} --cpp -o ${SYNODE_FBS_OUT} ${CMAKE_SOURCE_DIR}/protocol/schema/synaptic.fbs
  DEPENDS ${CMAKE_SOURCE_DIR}/protocol/schema/synaptic.fbs
  COMMENT "Compile protocol/schema/synaptic.fbs with flatc"
)

add_library(synode_protocol
  protocol/src/frame.cpp
  protocol/src/flat_frame.cpp
  protocol/src/opcode_catalog.cpp
  protocol/src/intent_distill.cpp
  protocol/src/speculative_tree.cpp
  protocol/src/status_query.cpp
  protocol/src/simulated_quic.cpp
  protocol/src/udp_quic.cpp
  protocol/src/udp_daemon.cpp
  protocol/src/udp_peer.cpp
  protocol/src/mtu_gate.cpp
  ${SYNODE_FBS_OUT}/synaptic_generated.h
)
target_include_directories(synode_protocol
  PUBLIC protocol/include
  PRIVATE protocol/src ${SYNODE_FBS_OUT} ${FLATBUFFERS_INCLUDE_DIR}
)
target_link_libraries(synode_protocol PUBLIC Threads::Threads)

add_library(synode_cli
  cli/src/args.cpp
  cli/src/quic_endpoint.cpp
  cli/src/mesh_catalog.cpp
  cli/src/enterprise_profile.cpp
  cli/src/init_command.cpp
  cli/src/up_command.cpp
  cli/src/status_command.cpp
  cli/src/step_command.cpp
  cli/src/command_catalog.cpp
  cli/src/devices.cpp
  cli/src/exit_record.cpp
  cli/src/console_page.cpp
  cli/src/console_server.cpp
  cli/src/console_command.cpp
  cli/src/daemon_record.cpp
  cli/src/daemon_command.cpp
  cli/src/session_transport.cpp
  cli/src/align.cpp
  cli/src/align_command.cpp
  cli/src/lesson_text.cpp
  cli/src/chat_transport.cpp
  cli/src/teachers.cpp
  cli/src/learn_catalog.cpp
)
target_include_directories(synode_cli
  PUBLIC cli/include
  PRIVATE cli/src
)
add_library(synode_mesh
  mesh/src/attachment.cpp
  mesh/src/sealed.cpp
  mesh/src/aes_gcm_seal.cpp
)
target_include_directories(synode_mesh PUBLIC mesh/include)
target_link_libraries(synode_mesh PUBLIC synode_protocol OpenSSL::Crypto)

add_library(synode_core
  core/src/speculative_node.cpp
  core/src/tree_draft.cpp
  core/src/tree_codec.cpp
  core/src/profile_numbers.cpp
  core/src/early_exit.cpp
  core/src/local_step.cpp
  core/src/prefill.cpp
  core/src/tree_verifier.cpp
  core/src/split_train.cpp
)
target_include_directories(synode_core PUBLIC core/include)
target_link_libraries(synode_core PUBLIC synode_protocol ${CMAKE_DL_LIBS})

add_library(synode_vip
  vip-agent/src/twin.cpp
  vip-agent/src/scheduler.cpp
  vip-agent/src/idle_graph.cpp
)
target_include_directories(synode_vip PUBLIC vip-agent/include)
target_link_libraries(synode_vip PUBLIC synode_protocol)

add_library(synode_connectors connectors/src/adapter.cpp)
target_include_directories(synode_connectors PUBLIC connectors/include)
target_link_libraries(synode_connectors PUBLIC synode_protocol)

find_library(SQLITE3_LIBRARY sqlite3)
if(NOT SQLITE3_LIBRARY)
  message(FATAL_ERROR "sqlite3 is required for the local learn catalog")
endif()
target_link_libraries(synode_cli PUBLIC synode_protocol synode_mesh synode_core synode_connectors ${SQLITE3_LIBRARY})

add_executable(synode cli/src/main.cpp)
target_link_libraries(synode PRIVATE synode_cli)

enable_testing()
add_test(
  NAME protocol_boundary
  COMMAND ${CMAKE_COMMAND} -DROOT=${CMAKE_SOURCE_DIR} -P ${CMAKE_SOURCE_DIR}/protocol/tests/boundary.cmake
)
add_executable(frame_roundtrip protocol/tests/frame_roundtrip.cpp)
target_link_libraries(frame_roundtrip PRIVATE synode_protocol)
add_test(NAME frame_roundtrip COMMAND frame_roundtrip)

add_executable(flat_roundtrip protocol/tests/flat_roundtrip.cpp)
target_link_libraries(flat_roundtrip PRIVATE synode_protocol)
add_test(NAME flat_roundtrip COMMAND flat_roundtrip)

add_executable(transport_exchange protocol/tests/transport_exchange.cpp)
target_link_libraries(transport_exchange PRIVATE synode_protocol)
add_test(NAME transport_exchange COMMAND transport_exchange)

add_executable(cli_commands cli/tests/commands.cpp)
target_link_libraries(cli_commands PRIVATE synode_cli)
add_test(NAME cli_commands COMMAND cli_commands)

add_executable(console_http cli/tests/console.cpp)
target_link_libraries(console_http PRIVATE synode_cli)
add_test(NAME console_http COMMAND console_http)

add_executable(cli_daemon cli/tests/daemon.cpp)
target_link_libraries(cli_daemon PRIVATE synode_cli)
add_test(NAME cli_daemon COMMAND cli_daemon)

add_executable(cli_align cli/tests/align.cpp)
target_link_libraries(cli_align PRIVATE synode_cli)
add_test(NAME cli_align COMMAND cli_align)

add_executable(cli_teach cli/tests/teach.cpp)
target_link_libraries(cli_teach PRIVATE synode_cli)
add_test(NAME cli_teach COMMAND cli_teach)

add_executable(speculative_tree core/tests/speculative_tree.cpp)
target_link_libraries(speculative_tree PRIVATE synode_core)
add_test(NAME speculative_tree COMMAND speculative_tree)

add_executable(early_exit core/tests/early_exit.cpp)
target_link_libraries(early_exit PRIVATE synode_core)
add_test(NAME early_exit COMMAND early_exit)

add_executable(local_step core/tests/local_step.cpp)
target_link_libraries(local_step PRIVATE synode_core)
add_test(NAME local_step COMMAND local_step)

set(SYNODE_NEURO_WEIGHTS ${CMAKE_BINARY_DIR}/split.weights)
set(SYNODE_NEURO_LIB "")
if(DEFINED ENV{NEURO_NETWORK_LIB})
  set(SYNODE_NEURO_LIB $ENV{NEURO_NETWORK_LIB})
elseif(EXISTS ${CMAKE_SOURCE_DIR}/../neuro-network/build/libpl_softai_neuro.dylib)
  set(SYNODE_NEURO_LIB ${CMAKE_SOURCE_DIR}/../neuro-network/build/libpl_softai_neuro.dylib)
elseif(EXISTS ${CMAKE_SOURCE_DIR}/../neuro-network/build/libpl_softai_neuro.so)
  set(SYNODE_NEURO_LIB ${CMAKE_SOURCE_DIR}/../neuro-network/build/libpl_softai_neuro.so)
endif()
add_custom_command(
  OUTPUT ${SYNODE_NEURO_WEIGHTS}
  COMMAND ${CMAKE_COMMAND} -E env NEURO_NETWORK_LIB=${SYNODE_NEURO_LIB}
          python3 ${CMAKE_SOURCE_DIR}/neuro/train_split.py --out ${SYNODE_NEURO_WEIGHTS} --epochs 80
  DEPENDS ${CMAKE_SOURCE_DIR}/neuro/train_split.py ${CMAKE_SOURCE_DIR}/neuro/samples.csv
  WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}/neuro
  COMMENT "Train the SYNODE early-exit head"
)
add_custom_target(synode_neuro_weights DEPENDS ${SYNODE_NEURO_WEIGHTS})
add_executable(neuro_head core/tests/neuro_head.cpp)
target_link_libraries(neuro_head PRIVATE synode_core)
add_dependencies(neuro_head synode_neuro_weights)
add_test(NAME neuro_head COMMAND neuro_head ${SYNODE_NEURO_WEIGHTS})
set_tests_properties(neuro_head PROPERTIES ENVIRONMENT "NEURO_NETWORK_LIB=${SYNODE_NEURO_LIB}")

add_executable(user_twin vip-agent/tests/twin.cpp)
target_link_libraries(user_twin PRIVATE synode_vip)
add_test(NAME user_twin COMMAND user_twin)

add_executable(direct_exchange mesh/tests/direct_exchange.cpp)
target_link_libraries(direct_exchange PRIVATE synode_mesh)
add_test(NAME direct_exchange COMMAND direct_exchange)

add_executable(connector_loopback connectors/tests/loopback.cpp)
target_link_libraries(connector_loopback PRIVATE synode_connectors)
add_test(NAME connector_loopback COMMAND connector_loopback)

add_executable(udp_loopback protocol/tests/udp_loopback.cpp)
target_link_libraries(udp_loopback PRIVATE synode_protocol)
add_test(NAME udp_loopback COMMAND udp_loopback)

add_executable(mtu_gate core/tests/mtu_gate.cpp)
target_link_libraries(mtu_gate PRIVATE synode_core)
add_test(NAME mtu_gate COMMAND mtu_gate)

add_executable(split_train core/tests/split_train.cpp)
target_link_libraries(split_train PRIVATE synode_core)
add_test(NAME split_train COMMAND split_train)

add_executable(rtt_scheduler vip-agent/tests/scheduler.cpp)
target_link_libraries(rtt_scheduler PRIVATE synode_vip synode_core)
add_test(NAME rtt_scheduler COMMAND rtt_scheduler)

add_executable(idle_graph vip-agent/tests/idle_graph.cpp)
target_link_libraries(idle_graph PRIVATE synode_vip)
add_test(NAME idle_graph COMMAND idle_graph)

add_executable(dialect vip-agent/tests/dialect.cpp)
target_link_libraries(dialect PRIVATE synode_vip synode_core synode_cli)
add_test(NAME dialect COMMAND dialect)

add_executable(sealed_exchange mesh/tests/sealed_exchange.cpp)
target_link_libraries(sealed_exchange PRIVATE synode_mesh)
add_test(NAME sealed_exchange COMMAND sealed_exchange)
