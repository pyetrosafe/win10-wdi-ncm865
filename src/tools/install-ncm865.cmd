@echo off
setlocal DisableDelayedExpansion
set "DRIVER_DIR=%~dp0"
if not "%~1"=="" set "DRIVER_DIR=%~f1"

for %%F in (ncm865-diag.inf ncm865-diag.sys ncm865-diag.cat wlanfw20.mbn bdwlan_wcn785x_2p0_ncm865.elf phy_ucode20.elf regdb.bin) do (
    if not exist "%DRIVER_DIR%\%%F" (
        echo Missing driver package file: %%F
        exit /b 2
    )
)

"%SystemRoot%\System32\pnputil.exe" /add-driver "%DRIVER_DIR%\ncm865-diag.inf" /install
exit /b %ERRORLEVEL%
