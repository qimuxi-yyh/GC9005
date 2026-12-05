foreach(_required IN ITEMS ELF RAW BIN LST OBJCOPY OBJDUMP SIZE SREC_CAT)
    if(NOT DEFINED ${_required})
        message(FATAL_ERROR "Missing argument: ${_required}")
    endif()
endforeach()

execute_process(COMMAND "${OBJCOPY}" -O binary "${ELF}" "${RAW}"
    COMMAND_ERROR_IS_FATAL ANY)
execute_process(COMMAND "${OBJDUMP}" --source --all-headers --demangle --line-numbers --wide "${ELF}"
    OUTPUT_FILE "${LST}" COMMAND_ERROR_IS_FATAL ANY)

include("${CMAKE_CURRENT_LIST_DIR}/crc.cmake")
execute_process(COMMAND "${SIZE}" --format=berkeley "${ELF}"
    COMMAND_ERROR_IS_FATAL ANY)
message(STATUS "Generated raw image: ${RAW}")
message(STATUS "Generated CPU1 image with CRC32: ${BIN}")
