@echo off
setlocal
cd /d "%~dp0"

set "INJECTOR=%~dp0build\bin\Release\SeriousBignessInject.exe"
set "DLL=%~dp0build\bin\Release\Il2cppBase.dll"

if not exist "%INJECTOR%" (
    echo Injector not built. Run build.ps1 first.
    exit /b 1
)
if not exist "%DLL%" (
    echo Trainer DLL not built. Run build.ps1 first.
    exit /b 1
)

"%INJECTOR%" --wait --dll "%DLL%"
exit /b %ERRORLEVEL%
