file(GLOB_RECURSE sources
  "${ROOT}/protocol/include/*.hpp"
  "${ROOT}/protocol/include/*.h"
  "${ROOT}/protocol/src/*.hpp"
  "${ROOT}/protocol/src/*.h"
  "${ROOT}/protocol/src/*.cpp"
  "${ROOT}/protocol/tests/*.cpp"
)
set(forbidden
  "pl/softai/synode/cli/"
  "pl/softai/synode/core/"
  "pl/softai/synode/vip/"
  "pl/softai/synode/mesh/"
  "pl/softai/synode/connectors/"
)
foreach(source ${sources})
  file(READ "${source}" text)
  foreach(token ${forbidden})
    string(FIND "${text}" "${token}" found)
    if(NOT found EQUAL -1)
      message(FATAL_ERROR "${source} includes ${token}")
    endif()
  endforeach()
endforeach()
