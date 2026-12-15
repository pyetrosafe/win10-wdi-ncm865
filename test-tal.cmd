@echo off
setlocal
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
for /f "usebackq delims=" %%i in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSPATH=%%i"
if not defined VSPATH exit /b 1
call "%VSPATH%\VC\Auxiliary\Build\vcvars64.bat" 10.0.19041.0
if errorlevel 1 exit /b 1
pushd "%~dp0" || exit /b 1
if not exist build mkdir build
cl /nologo /W4 /WX /D_AMD64_ /DAMD64 /DNDIS_MINIPORT_DRIVER /DNDIS680_MINIPORT=1 /DNTDDI_VERSION=0x0A000008 /I"%WindowsSdkDir%Include\10.0.19041.0\km" /Fobuild\tal_test.obj /Febuild\tal_test.exe tal_test.c
if errorlevel 1 goto done
build\tal_test.exe
:done
set "RESULT=%ERRORLEVEL%"
popd
exit /b %RESULT%
