@echo off
setlocal DisableDelayedExpansion
set "VENDOR=%~dp0..\Qualcomm NCM865 WIFI Drivers_3.1.0.1430"
set "FIRMWARE=%VENDOR%\wlanfw20.mbn"
if not "%~3"=="" set "FIRMWARE=%~f3"
if "%~4"=="" (
    echo Supply the upstream bus=pci regulatory database as argument 4.
    exit /b 1
)
set "REGDB=%~f4"
for %%I in ("%FIRMWARE%" "%REGDB%" "%VENDOR%\bdwlan_wcn785x_2p0_ncm865.elf" "%VENDOR%\phy_ucode20.elf") do (
    if not exist "%%~fI" (
        echo Required package input not found: "%%~fI"
        exit /b 1
    )
)
pushd "%~dp0" || exit /b 1
call build.cmd
if errorlevel 1 goto done
set "KIT=%ProgramFiles(x86)%\Windows Kits\10"
set "OUT=build\package"
if /i "%~1"=="test" set "OUT=build\current-test"
if not "%~5"=="" set "OUT=%~5"
for %%I in ("%OUT%") do set "OUT=%%~fI"
if not exist "%OUT%\" (
    mkdir "%OUT%"
    if errorlevel 1 goto done
)
copy /y wdi\ncm865-diag.inf "%OUT%\" >nul
if errorlevel 1 goto done
copy /y build\ncm865-diag.sys "%OUT%\" >nul
if errorlevel 1 goto done
copy /y "%FIRMWARE%" "%OUT%\wlanfw20.mbn" >nul
if errorlevel 1 goto done
copy /y "%REGDB%" "%OUT%\regdb.bin" >nul
if errorlevel 1 goto done
copy /y "%VENDOR%\bdwlan_wcn785x_2p0_ncm865.elf" "%OUT%\bdwlan_wcn785x_2p0_ncm865.elf" >nul
if errorlevel 1 goto done
copy /y "%VENDOR%\phy_ucode20.elf" "%OUT%\phy_ucode20.elf" >nul
if errorlevel 1 goto done
"%KIT%\Tools\x64\infverif.exe" /w "%OUT%\ncm865-diag.inf"
if errorlevel 1 goto done
if /i "%~1"=="test" (
    "%KIT%\bin\10.0.19041.0\x64\signtool.exe" sign /s My /sha1 "%~2" /fd SHA256 "%OUT%\ncm865-diag.sys"
    if errorlevel 1 goto done
)
"%KIT%\bin\10.0.19041.0\x86\Inf2Cat.exe" /driver:"%OUT%" /os:10_VB_X64 /uselocaltime
if errorlevel 1 goto done
if /i "%~1"=="test" (
    "%KIT%\bin\10.0.19041.0\x64\signtool.exe" sign /s My /sha1 "%~2" /fd SHA256 "%OUT%\ncm865-diag.cat"
    if errorlevel 1 goto done
    "%KIT%\bin\10.0.19041.0\x64\signtool.exe" verify /pa /c "%OUT%\ncm865-diag.cat" "%OUT%\ncm865-diag.sys"
    if errorlevel 1 goto done
    "%KIT%\bin\10.0.19041.0\x64\signtool.exe" verify /pa /c "%OUT%\ncm865-diag.cat" "%OUT%\wlanfw20.mbn"
)
:done
set "RESULT=%ERRORLEVEL%"
popd
exit /b %RESULT%
