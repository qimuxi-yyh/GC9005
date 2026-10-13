
@echo off
setlocal enabledelayedexpansion

::1 step generate elf file
::2 step execute this bat file
::3 step generate bin file

set p1=%1

:: find ELF: try %2.elf first, then auto-detect any *.elf
SET ELF_FILE_NAME=
if not "%2"=="" if exist "%2.elf" (
    SET ELF_FILE_NAME=%2.elf
)
if not defined ELF_FILE_NAME (
    for %%f in (*.elf) do SET ELF_FILE_NAME=%%f
)
if not defined ELF_FILE_NAME (
    echo No .elf file found, please compile first.
    exit /b 1
)

for %%f in ("%ELF_FILE_NAME%") do set BASE_NAME=%%~nf
SET MID_FILE_NAME=%BASE_NAME%_mid.bin
SET BIN_FILE_NAME=%BASE_NAME%_bak.bin

echo ELF: %ELF_FILE_NAME%
echo Toolchain: %p1%

IF exist "%ELF_FILE_NAME%" (

  %p1%/NUCLEI/RISC-V-GCC-NUCLEI/2022.05/bin/riscv-nuclei-elf-objcopy -O binary "%ELF_FILE_NAME%" "%MID_FILE_NAME%"
  if errorlevel 1 (
      echo objcopy failed
      exit /b 1
  )

  for %%a in (%MID_FILE_NAME%) do set /a mid_file_size=%%~za

  set /a remainder=mid_file_size %% 4
  if !remainder! neq 0 (
    set /a padding_bytes=4 - !remainder!
  ) else (
    set padding_bytes=0
  )

  if !padding_bytes! gtr 0 (
    for /l %%i in (1,1,!padding_bytes!) do (
      echo... >> temp_padding.bin
    )
    echo Generate %BIN_FILE_NAME%
    copy /b /y %MID_FILE_NAME% + temp_padding.bin %BIN_FILE_NAME%
    DEL /F /Q temp_padding.bin
  ) else (
    echo No padding needed, file already 4-byte aligned
    copy /b /y %MID_FILE_NAME% %BIN_FILE_NAME%
  )
  DEL /F /Q %MID_FILE_NAME%

  echo Add CRC32 At the end of the document
  echo -------------------------------------
  for %%b in (%BIN_FILE_NAME%) do set bin_file_size=%%~zb
  echo C:\SREC\srec_cat.exe %BIN_FILE_NAME% -Binary -crop 0 !bin_file_size! -crc32-b-e !bin_file_size! -o cpu0.bin -Binary
  C:\SREC\srec_cat.exe %BIN_FILE_NAME% -Binary -crop 0 !bin_file_size! -crc32-l-e !bin_file_size! -o cpu0.bin -Binary
  if errorlevel 1 (
      echo srec_cat failed, check if C:\SREC\srec_cat.exe exists
      exit /b 1
  )
  echo -------------------------------------
  echo Add CRC32 Success!

  echo Delete %BIN_FILE_NAME%
  DEL /F /Q %BIN_FILE_NAME%
  exit

) ELSE (

  echo No %ELF_FILE_NAME%, please try to compile again.
  exit /b 1

)
