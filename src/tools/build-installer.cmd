@echo off
setlocal
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
for /f "usebackq delims=" %%i in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSPATH=%%i"
if not defined VSPATH exit /b 1
call "%VSPATH%\VC\Auxiliary\Build\vcvars64.bat" 10.0.19041.0
if errorlevel 1 exit /b 1
pushd "%~dp0" || exit /b 1

set "OUT=..\build\installer"
if not exist "%OUT%" mkdir "%OUT%"
set "EXE=%OUT%\NCM865 Wi-Fi Driver Installer.exe"
set "RC=..\build\installer\version.res"

set "RCPATH=%ProgramFiles(x86)%\Windows Kits\10\bin\10.0.19041.0\x64\rc.exe"
if not exist "%RCPATH%" set "RCPATH=%ProgramFiles(x86)%\Windows Kits\10\bin\10.0.19041.0\x86\rc.exe"
if not exist "%RCPATH%" (
    for /f "usebackq delims=" %%i in (`dir /b /o-n "%ProgramFiles(x86)%\Windows Kits\10\bin" 2^>nul`) do (
        if exist "%ProgramFiles(x86)%\Windows Kits\10\bin\%%i\x64\rc.exe" (
            set "RCPATH=%ProgramFiles(x86)%\Windows Kits\10\bin\%%i\x64\rc.exe"
            goto :rcfound
        )
    )
)
:rcfound

"%RCPATH%" /fo "%RC%" ncm865-installer.rc
if errorlevel 1 goto done

cl /nologo /O2 /W4 /WX /DUNICODE /D_UNICODE /Fe:"%EXE%" ncm865-installer.c "%RC%" /link /SUBSYSTEM:WINDOWS shell32.lib
if errorlevel 1 goto done

copy /y ..\run-boot-probe.ps1 "%OUT%\" >nul
if errorlevel 1 goto done
copy /y ..\read-boot-probe.ps1 "%OUT%\" >nul
if errorlevel 1 goto done
copy /y ..\build\current-test\ncm865-diag.inf "%OUT%\" >nul
if errorlevel 1 goto done
copy /y ..\build\current-test\ncm865-diag.sys "%OUT%\" >nul
if errorlevel 1 goto done
copy /y ..\build\current-test\ncm865-diag.cat "%OUT%\" >nul
if errorlevel 1 goto done
copy /y ..\build\current-test\wlanfw20.mbn "%OUT%\" >nul
if errorlevel 1 goto done
copy /y ..\build\current-test\regdb.bin "%OUT%\" >nul
if errorlevel 1 goto done
copy /y ..\build\current-test\bdwlan_wcn785x_2p0_ncm865.elf "%OUT%\" >nul
if errorlevel 1 goto done
copy /y ..\build\current-test\phy_ucode20.elf "%OUT%\" >nul
if errorlevel 1 goto done

if not "%~1"=="" (
    "%ProgramFiles(x86)%\Windows Kits\10\bin\10.0.19041.0\x64\signtool.exe" sign /s My /sha1 "%~1" /fd SHA256 "%EXE%"
    if errorlevel 1 goto done
)
echo built %EXE%
:done
set "RESULT=%ERRORLEVEL%"
popd
exit /b %RESULT%
