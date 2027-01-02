# Test only inside an isolated directory in the build tree.
string(RANDOM LENGTH 12 token)
set(work "${CMAKE_CURRENT_BINARY_DIR}/check-${token}")
file(MAKE_DIRECTORY "${work}")
set(sections "${CMAKE_CURRENT_BINARY_DIR}/sections.bin")

function(check_build input parts output expected)
  execute_process(COMMAND "${BUILDER}" "${input}" "${parts}" "${output}"
    WORKING_DIRECTORY "${work}" RESULT_VARIABLE result ERROR_VARIABLE error)
  if(expected STREQUAL "match")
    if(NOT result EQUAL 0)
      message(FATAL_ERROR "Rebuild failed: ${error}")
    endif()
    file(SHA256 "${work}/${output}" digest)
    if(NOT digest STREQUAL "962aa7a09765a97164af67098877a8fe5b7f1ea9db738561eb466b7600fd241c")
      message(FATAL_ERROR "Unexpected output hash ${digest}")
    endif()
  elseif(result EQUAL 0 OR NOT error MATCHES "${expected}")
    message(FATAL_ERROR "Expected rejection matching ${expected}, got ${error}")
  endif()
endfunction()

# Always exercise the source-only path, including on reference-equipped CI.
check_build("-" "${sections}" clean.sfc match)
if(NOT ROM STREQUAL "-")
  check_build("${ROM}" "${sections}" compared.sfc match)
endif()
string(REPEAT "X" 512 prefix)
file(WRITE "${work}/prefix" "${prefix}")
execute_process(COMMAND "${CMAKE_COMMAND}" -E cat prefix clean.sfc WORKING_DIRECTORY "${work}"
  OUTPUT_FILE "${work}/headered.smc" COMMAND_ERROR_IS_FATAL ANY)
check_build(headered.smc "${sections}" stripped.sfc match)
check_build(headered.smc "${sections}" headered.smc "headered.smc")
file(SIZE "${work}/headered.smc" length)
if(NOT length EQUAL 1049088)
  message(FATAL_ERROR "Input was overwritten")
endif()

# Replace SEI at reset with NOP without changing the linked length.
file(COPY "${sections}" DESTINATION "${work}")
file(WRITE "${work}/bad.s" ".segment \"CODE\"\n nop\n .incbin \"sections.bin\", 1\n")
execute_process(COMMAND "${CA65}" bad.s -o bad.o WORKING_DIRECTORY "${work}"
  COMMAND_ERROR_IS_FATAL ANY)
file(SIZE "${sections}" linked_size)
file(WRITE "${work}/bad.cfg" "MEMORY { ROM: start = 0, size = ${linked_size}; }\nSEGMENTS { CODE: load = ROM, type = ro; }\n")
execute_process(COMMAND "${LD65}" -C bad.cfg -o bad.bin bad.o WORKING_DIRECTORY "${work}"
  COMMAND_ERROR_IS_FATAL ANY)
check_build("-" bad.bin bad.sfc "Rebuild rejected")
check_build(clean.sfc bad.bin bad.sfc "Mismatch at file offset 0x000000")
# Replace the first reserved house index before the builder resolves it.
# Locate LDA $01bd followed by CMP #0, BEQ, INC $00, CMP #1. Linked
# sections preceding TRAINING grow as more routines are reconstructed.
file(READ "${sections}" linked HEX)
string(FIND "${linked}" "adbd01c900f044e600c901" compare)
math(EXPR alignment "${compare} % 2")
if(compare LESS 0 OR NOT alignment EQUAL 0)
  message(FATAL_ERROR "Missing training house comparison")
endif()
math(EXPR house "${compare} / 2 + 4")
math(EXPR after "${house} + 1")
file(WRITE "${work}/house.s" ".segment \"CODE\"\n .incbin \"sections.bin\", 0, ${house}\n .byte 1\n .incbin \"sections.bin\", ${after}\n")
execute_process(COMMAND "${CA65}" house.s -o house.o WORKING_DIRECTORY "${work}"
  COMMAND_ERROR_IS_FATAL ANY)
execute_process(COMMAND "${LD65}" -C bad.cfg -o house.bin house.o WORKING_DIRECTORY "${work}"
  COMMAND_ERROR_IS_FATAL ANY)
check_build(clean.sfc house.bin bad.sfc "Invalid training house operand 0")
check_build(clean.sfc prefix bad.sfc "Incomplete linked section")
file(APPEND "${work}/sections.bin" "X")
check_build(clean.sfc sections.bin bad.sfc "Unexpected linked section layout")
if(EXISTS "${work}/bad.sfc")
  message(FATAL_ERROR "Published an invalid cartridge")
endif()
file(REMOVE_RECURSE "${work}")
