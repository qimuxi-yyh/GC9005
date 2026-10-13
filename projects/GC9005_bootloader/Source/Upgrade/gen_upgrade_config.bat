@echo off
powershell -ExecutionPolicy Bypass -File "%~dp0gen_upgrade_config.ps1" %*
if %errorlevel% neq 0 (
    pause
)
