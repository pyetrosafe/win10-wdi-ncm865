@echo off
setlocal
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
for /f "usebackq delims=" %%i in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSPATH=%%i"
if not defined VSPATH exit /b 1
call "%VSPATH%\VC\Auxiliary\Build\vcvars64.bat" 10.0.19041.0
if errorlevel 1 exit /b 1
pushd "%~dp0" || exit /b 1
if not exist build mkdir build
cl /nologo /c /kernel /GS /W4 /WX /D_AMD64_ /DAMD64 /DNDIS_MINIPORT_DRIVER /DNDIS680_MINIPORT=1 /DNTDDI_VERSION=0x0A000008 /I"%WindowsSdkDir%Include\10.0.19041.0\km" /I"%WindowsSdkDir%Include\10.0.19041.0\km\crt" /Fobuild\ pci.c mhi.c bootimage.c
if errorlevel 1 goto done
cl /nologo /c /kernel /GS /W4 /WX /D_AMD64_ /DAMD64 /DNDIS_MINIPORT_DRIVER /DNDIS680_MINIPORT=1 /DNTDDI_VERSION=0x0A000008 /I"%WindowsSdkDir%Include\10.0.19041.0\km" /Fobuild\diagnostic.obj wdi\diagnostic.c
if errorlevel 1 goto done
cl /nologo /c /kernel /GS /W4 /WX /D_AMD64_ /DAMD64 /DNDIS_MINIPORT_DRIVER /DNDIS680_MINIPORT=1 /DNTDDI_VERSION=0x0A000008 /I"%WindowsSdkDir%Include\10.0.19041.0\km" /Fobuild\bssindication.obj wdi\bssindication.c
if errorlevel 1 goto done
cl /nologo /c /kernel /GS /W4 /WX /D_AMD64_ /DAMD64 /DNDIS_MINIPORT_DRIVER /DNDIS680_MINIPORT=1 /DNTDDI_VERSION=0x0A000008 /I"%WindowsSdkDir%Include\10.0.19041.0\km" /Fobuild\tal.obj tal.c
if errorlevel 1 goto done
cl /nologo /c /kernel /GS /W4 /WX /D_AMD64_ /DAMD64 /DNDIS_MINIPORT_DRIVER /DNDIS680_MINIPORT=1 /DNTDDI_VERSION=0x0A000008 /I"%WindowsSdkDir%Include\10.0.19041.0\km" /Fobuild\wdicaps.obj wdicaps.c
if errorlevel 1 goto done
cl /nologo /c /kernel /GS /W4 /WX /D_AMD64_ /DAMD64 /DNTDDI_VERSION=0x0A000008 /I"%WindowsSdkDir%Include\10.0.19041.0\km" /Fobuild\ bootdma.c mhictx.c wlfwmem.c wlfwrange.c wlfwfile.c dpplan.c wmiinit.c rxplan.c httplan.c htccredit.c wmivdev.c wmiscan.c wmibeacon.c wdibss.c cerxstate.c resetguard.c rsn.c wmipeer.c wmiconn.c dot11assoc.c peerassoc.c wmimgmt.c mgmttxstate.c wdiconnect.c rddmassert.c ipcrtx.c
if errorlevel 1 goto done
cl /nologo /c /kernel /GS /W4 /WX /D_AMD64_ /DAMD64 /DNDIS_MINIPORT_DRIVER /DNDIS680_MINIPORT=1 /DNTDDI_VERSION=0x0A000008 /I"%WindowsSdkDir%Include\10.0.19041.0\km" /Fobuild\mhiboot.obj mhiboot.c
if errorlevel 1 goto done
cl /nologo /c /kernel /GS /W4 /WX /D_AMD64_ /DAMD64 /DNTDDI_VERSION=0x0A000008 /I"%WindowsSdkDir%Include\10.0.19041.0\km" /Fobuild\ bhi.c bhiio.c
if errorlevel 1 goto done
cl /nologo /c /kernel /GS /W4 /WX /Fobuild\firmware.obj firmware.c
if errorlevel 1 goto done
link /nologo /driver /subsystem:native,10.00 /machine:x64 /entry:GsDriverEntry /nodefaultlib /integritycheck /out:build\ncm865-diag.sys /libpath:"%WindowsSdkDir%Lib\10.0.19041.0\km\x64" build\diagnostic.obj build\bssindication.obj build\tal.obj build\wdicaps.obj build\pci.obj build\mhi.obj build\bootimage.obj build\bootdma.obj build\firmware.obj build\bhi.obj build\bhiio.obj build\mhiboot.obj build\mhictx.obj build\wlfwmem.obj build\wlfwrange.obj build\wlfwfile.obj build\dpplan.obj build\wmiinit.obj build\rxplan.obj build\httplan.obj build\htccredit.obj build\wmivdev.obj build\wmiscan.obj build\wmibeacon.obj build\wdibss.obj build\cerxstate.obj build\resetguard.obj build\rsn.obj build\wmipeer.obj build\wmiconn.obj build\dot11assoc.obj build\peerassoc.obj build\wmimgmt.obj build\mgmttxstate.obj build\wdiconnect.obj build\rddmassert.obj build\ipcrtx.obj cng.lib ndis.lib ntoskrnl.lib hal.lib bufferoverflowfastfailk.lib
:done
set "RESULT=%ERRORLEVEL%"
popd
exit /b %RESULT%
