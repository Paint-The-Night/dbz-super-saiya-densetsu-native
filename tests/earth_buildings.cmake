set(map "${CMAKE_CURRENT_BINARY_DIR}/earth-buildings.ppm")
execute_process(COMMAND "${PROGRAM}" "${ROM}" "${map}" --buildings
                COMMAND_ERROR_IS_FATAL ANY)
file(SHA256 "${map}" digest)
file(REMOVE "${map}")
if(NOT digest STREQUAL "5be4b710393bcf513192fe09e2fadd3f1e8a0ffd30b902ad3460718e176d5772")
  message(FATAL_ERROR "Unexpected opening Earth map with buildings (${digest})")
endif()
