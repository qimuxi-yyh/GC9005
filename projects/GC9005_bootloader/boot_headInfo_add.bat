::Used for bootloader upgrade itself, add information to the head of the bootloader.bin file
::by Zhu Jiahai

@echo off

set ProjectName=GC9005_bootloader
set BIN_FILE_NAME=boot_tmp.bin
set OUTPUT_BIN_FILE_NAME=bootloader.bin
set MAGIC_NUM=0x48494948
set SREC_PATH=C:\SREC
set p1=%1


set ELF_FILE_NAME=%ProjectName%.elf
SETLOCAL ENABLEDELAYEDEXPANSION

IF exist "%ELF_FILE_NAME%" (

  echo "Generate %BIN_FILE_NAME%"
  %p1%\NUCLEI\RISC-V-GCC-NUCLEI\2022.05\bin\riscv-nuclei-elf-objcopy -O binary "%ELF_FILE_NAME%"  "%BIN_FILE_NAME%"
  
  echo "-------------------------------------"
  echo "Add Head Infomation  at the beginning of .bin file"
  echo "-------------------------------------"

  for %%b in (%BIN_FILE_NAME%) do set MyFileSize=%%~zb
  set /a myfilesizeAddCrcSize=!MyFileSize!+4
  %SREC_PATH%\srec_cat.exe  %BIN_FILE_NAME%  -Binary -crop 0 !myfilesize! -crc32-l-e !myfilesize!   -o boot.bin -Binary
  %SREC_PATH%\srec_cat.exe  boot.bin  -Binary -crop !myfilesize! !myfilesizeAddCrcSize! -offset -!myfilesize! -o bootCrc.bin -Binary
  echo %SREC_PATH%\srec_cat.exe  -generate 0x0 0x4 -constant-l-e !myfilesize! 4 bootCrc.bin -Binary -offset 0x4 -generate 0x8 0xC -constant-l-e %MAGIC_NUM% 4 -generate 0xC 0x10 -constant-l-e 0x0 4 %BIN_FILE_NAME% -Binary -offset 0x10  -o %OUTPUT_BIN_FILE_NAME% -Binary
  %SREC_PATH%\srec_cat.exe  -generate 0x0 0x4 -constant-l-e !myfilesize! 4 bootCrc.bin -Binary -offset 0x4 -generate 0x8 0xC -constant-l-e %MAGIC_NUM% 4 -generate 0xC 0x10 -constant-l-e 0x0 4 %BIN_FILE_NAME% -Binary -offset 0x10  -o %OUTPUT_BIN_FILE_NAME% -Binary
  echo "Create %OUTPUT_BIN_FILE_NAME% successful"
  
  DEL /F /Q boot.bin
  DEL /F /Q bootCrc.bin
  DEL /F /Q %BIN_FILE_NAME%
  exit

) ELSE (

  echo "No %ELF_FILE_NAME%, please try to compile again."
  exit

)
