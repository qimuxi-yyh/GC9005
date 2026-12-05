cmake_minimum_required(VERSION 3.24)

# Keep compiler probe .c files outside the Studio project source tree.
cmake_path(IS_PREFIX CMAKE_CURRENT_SOURCE_DIR "${CMAKE_BINARY_DIR}" NORMALIZE _in_project)
if(_in_project)
    message(FATAL_ERROR "Use cmake --preset nuclei, or choose a build directory outside AHMI_SW.")
endif()

if(NOT DEFINED CMAKE_TOOLCHAIN_FILE)
    set(CMAKE_TOOLCHAIN_FILE "${CMAKE_CURRENT_LIST_DIR}/cmake/riscv-gcc.cmake"
        CACHE FILEPATH "GC9005 cross compiler toolchain")
endif()
project(GC9005AHMI LANGUAGES C CXX ASM)

# This override is useful for validating these files outside the source checkout.
set(GC9005_PROJECT_DIR "${CMAKE_CURRENT_SOURCE_DIR}" CACHE PATH "Existing CPU1 project directory")
get_filename_component(GC9005_PROJECT_DIR "${GC9005_PROJECT_DIR}" ABSOLUTE)
get_filename_component(GC9005_SDK_ROOT "${GC9005_PROJECT_DIR}/../.." ABSOLUTE)
if(NOT EXISTS "${GC9005_PROJECT_DIR}/rtconfig.h")
    message(FATAL_ERROR "GC9005_PROJECT_DIR must point to the existing AHMI_SW project")
endif()
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
# Ignore generated files without changing the SDK's existing .gitignore.
file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/.gitignore" "*\n")
set(CMAKE_C_USE_RESPONSE_FILE_FOR_INCLUDES ON)
set(CMAKE_CXX_USE_RESPONSE_FILE_FOR_INCLUDES ON)
set(CMAKE_ASM_USE_RESPONSE_FILE_FOR_INCLUDES ON)
set(CMAKE_C_USE_RESPONSE_FILE_FOR_OBJECTS ON)
set(CMAKE_CXX_USE_RESPONSE_FILE_FOR_OBJECTS ON)

include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/studio_sources.cmake")
foreach(_source IN LISTS GC9005_STUDIO_SOURCES)
    if(NOT EXISTS "${_source}")
        message(FATAL_ERROR "Missing source: ${_source}. Refresh cmake/studio_sources.cmake after updating Studio.")
    endif()
endforeach()

set(GC9005_LINKER_SCRIPT "${GC9005_SDK_ROOT}/linkscripts/COMMON/gcc_gc9005_flashxip_200pins_DDR_32M.ld"
    CACHE FILEPATH "Linker script used by the current Studio Debug configuration")
set(GC9005_SREC_CAT "C:/SREC/srec_cat.exe" CACHE FILEPATH "SRecord executable for the existing CPU1 CRC format")
if(NOT EXISTS "${GC9005_LINKER_SCRIPT}" OR NOT EXISTS "${GC9005_SREC_CAT}")
    message(FATAL_ERROR "Check GC9005_LINKER_SCRIPT and GC9005_SREC_CAT")
endif()

add_executable(GC9005AHMI ${GC9005_STUDIO_SOURCES})
set_target_properties(GC9005AHMI PROPERTIES
    SUFFIX ".elf" LINKER_LANGUAGE CXX
    C_STANDARD 11 C_STANDARD_REQUIRED YES C_EXTENSIONS YES
    CXX_STANDARD 11 CXX_STANDARD_REQUIRED YES CXX_EXTENSIONS YES
    LINK_DEPENDS "${GC9005_LINKER_SCRIPT}")

foreach(_language IN ITEMS C CXX ASM)
    target_include_directories(GC9005AHMI PRIVATE
        "$<$<COMPILE_LANGUAGE:${_language}>:${GC9005_STUDIO_${_language}_INCLUDES}>")
endforeach()
target_compile_options(GC9005AHMI PRIVATE
    -msmall-data-limit=8 -mno-save-restore -O2
    -ffunction-sections -fdata-sections -fno-common -g
    "$<$<COMPILE_LANGUAGE:C,CXX>:-include${GC9005_PROJECT_DIR}/rtconfig_preinc.h>"
    "$<$<COMPILE_LANGUAGE:CXX>:-fabi-version=0>"
    "$<$<COMPILE_LANGUAGE:ASM>:SHELL:-x assembler-with-cpp>")

if(CMAKE_C_COMPILER_VERSION VERSION_GREATER_EQUAL 14)
    # SBM headers use uint8_t/uint32_t without including stdint.h.
    # Supply it only for this translation unit in the independent build.
    set_property(SOURCE "${GC9005_PROJECT_DIR}/APP/ahmi/sbm/core/SBM1c1.c"
        APPEND PROPERTY COMPILE_OPTIONS -include stdint.h)
endif()

target_link_options(GC9005AHMI PRIVATE
    -msmall-data-limit=8 -mno-save-restore -O2
    -ffunction-sections -fdata-sections -fno-common -g
    "-T${GC9005_LINKER_SCRIPT}" -nostartfiles -Wl,--gc-sections
    "-Wl,-Map,${CMAKE_CURRENT_BINARY_DIR}/GC9005AHMI.map" --specs=nano.specs --specs=nosys.specs)
foreach(_syscall IN ITEMS _isatty _write _sbrk _read _close _fstat _lseek)
    target_link_options(GC9005AHMI PRIVATE "-Wl,--undefined=${_syscall}")
endforeach()
target_link_libraries(GC9005AHMI PRIVATE stdc++ c m)

add_custom_command(
    OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/GC9005AHMI.bin"
        "${CMAKE_CURRENT_BINARY_DIR}/cpu1.bin" "${CMAKE_CURRENT_BINARY_DIR}/GC9005AHMI.lst"
    COMMAND "${CMAKE_COMMAND}"
        "-DELF=$<TARGET_FILE:GC9005AHMI>"
        "-DRAW=${CMAKE_CURRENT_BINARY_DIR}/GC9005AHMI.bin"
        "-DBIN=${CMAKE_CURRENT_BINARY_DIR}/cpu1.bin"
        "-DLST=${CMAKE_CURRENT_BINARY_DIR}/GC9005AHMI.lst"
        "-DOBJCOPY=${CMAKE_OBJCOPY}" "-DOBJDUMP=${CMAKE_OBJDUMP}"
        "-DSIZE=${CMAKE_SIZE}" "-DSREC_CAT=${GC9005_SREC_CAT}"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/finalize.cmake"
    DEPENDS GC9005AHMI "${CMAKE_CURRENT_SOURCE_DIR}/cmake/finalize.cmake"
        "${CMAKE_CURRENT_SOURCE_DIR}/cmake/crc.cmake"
    VERBATIM)
add_custom_target(cpu1_image ALL DEPENDS
    "${CMAKE_CURRENT_BINARY_DIR}/GC9005AHMI.bin"
    "${CMAKE_CURRENT_BINARY_DIR}/cpu1.bin" "${CMAKE_CURRENT_BINARY_DIR}/GC9005AHMI.lst")

list(LENGTH GC9005_STUDIO_SOURCES _source_count)
message(STATUS "GC9005 sources: ${_source_count}; compiler: ${CMAKE_C_COMPILER}")
message(STATUS "Studio and SCons configuration files are read without regeneration.")
