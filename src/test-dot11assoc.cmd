@echo off
setlocal
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
for /f "usebackq delims=" %%i in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSPATH=%%i"
if not defined VSPATH exit /b 1
call "%VSPATH%\VC\Auxiliary\Build\vcvars64.bat" 10.0.19041.0
if errorlevel 1 exit /b 1
pushd "%~dp0" || exit /b 1
if not exist build mkdir build
if not exist build\dot11assoc-test mkdir build\dot11assoc-test
cl /nologo /W4 /WX /Febuild\dot11assoc_test.exe /Fobuild\dot11assoc-test\ dot11assoc.c dot11assoc_test.c
if errorlevel 1 goto done
build\dot11assoc_test.exe
:done
set "RESULT=%ERRORLEVEL%"
popd
exit /b %RESULT%
