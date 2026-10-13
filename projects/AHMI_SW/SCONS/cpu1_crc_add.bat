@echo off
setlocal enabledelayedexpansion

:: Change to the directory where this .bat file lives
cd /d "%~dp0"

:: Project root is one level up (where rtthread.bin lives)
set "PROJECT_DIR=%~dp0.."

echo ========================================
echo   cpu0_crc_add - Generate cpu0.bin
echo   Project: %PROJECT_DIR%
echo ========================================
echo.

:: --- Find Python ---
set "PYTHON="

:: 1. Try common command names in PATH
for %%c in (python python3 py) do (
    where %%c >nul 2>nul
    if not errorlevel 1 (
        %%c --version >nul 2>nul
        if not errorlevel 1 (
            set "PYTHON=%%c"
            goto :found_python
        )
    )
)

:: 2. Try known absolute paths
for %%p in (
    "D:\msys64\mingw32\bin\python3.exe"
    "D:\msys64\mingw64\bin\python3.exe"
    "C:\msys64\mingw32\bin\python3.exe"
    "D:\RT-ThreadStudio\platform\env_released\env\tools\Python27\python.exe"
    "C:\Python312\python.exe"
    "C:\Python311\python.exe"
    "C:\Python310\python.exe"
) do (
    if exist %%p (
        %%p --version >nul 2>nul
        if not errorlevel 1 (
            set "PYTHON=%%p"
            goto :found_python
        )
    )
)

echo [ERROR] Python not found. Please install Python and add it to PATH.
goto :end

:found_python
echo Using Python: !PYTHON!
echo.
!PYTHON! "%~dp0cpu1_crc_add.py" "%PROJECT_DIR%"

:end
echo.
echo Press any key to exit...
pause >nul