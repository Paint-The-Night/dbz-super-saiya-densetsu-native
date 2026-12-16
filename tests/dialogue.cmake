function(check_script script expected)
  set(path "${CMAKE_CURRENT_BINARY_DIR}/dialogue-${script}.ppm")
  execute_process(COMMAND "${PROGRAM}" --script "${script}" "${path}" ${ARGN}
                  COMMAND_ERROR_IS_FATAL ANY)
  file(SHA256 "${path}" digest)
  file(REMOVE "${path}")
  if(NOT digest STREQUAL expected)
    message(FATAL_ERROR "Unexpected dialogue for script ${script} (${digest})")
  endif()
endfunction()

check_script(19 866431641c4911fb8e42a76df164861c1d7e7380cef904b75362565b7fca9595 4019)
check_script(63 fbf63020c9f283a0e872ef0ba5adec7636385b425cd03f0ea6de59869a8d365b)
