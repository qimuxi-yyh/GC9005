foreach(_required IN ITEMS RAW BIN SREC_CAT)
    if(NOT DEFINED ${_required})
        message(FATAL_ERROR "Missing CRC argument: ${_required}")
    endif()
endforeach()
if("${RAW}" STREQUAL "${BIN}")
    message(FATAL_ERROR "The raw image and CRC image must use different paths")
endif()

file(SIZE "${RAW}" _raw_size)
math(EXPR _remainder "${_raw_size} % 4")
set(_aligned_size "${_raw_size}")
set(_padding_arguments)
if(NOT _remainder EQUAL 0)
    math(EXPR _padding_count "4 - ${_remainder}")
    foreach(_padding RANGE 1 ${_padding_count})
        # Match the exact five bytes from the existing CMD echo padding.
        # SRecord fills binary addresses, avoiding Windows text newline conversion.
        foreach(_byte IN ITEMS 0x2e 0x2e 0x20 0x0d 0x0a)
            math(EXPR _next_address "${_aligned_size} + 1")
            list(APPEND _padding_arguments -fill "${_byte}" "${_aligned_size}" "${_next_address}")
            set(_aligned_size "${_next_address}")
        endforeach()
    endforeach()
endif()
execute_process(COMMAND "${SREC_CAT}" "${RAW}" -Binary ${_padding_arguments}
    -crop 0 "${_aligned_size}" -crc32-l-e "${_aligned_size}" -o "${BIN}" -Binary
    COMMAND_ERROR_IS_FATAL ANY)
