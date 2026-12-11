param(
    [Parameter(Mandatory = $true)][string]$Inf,
    [int]$WaitSeconds = 600
)

$ErrorActionPreference = 'Continue'

function Test-Administrator {
    $id = [Security.Principal.WindowsIdentity]::GetCurrent()
    $principal = New-Object Security.Principal.WindowsPrincipal($id)
    return $principal.IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)
}

if (-not (Test-Administrator)) {
    $scriptPath = $MyInvocation.MyCommand.Path
    $argList = @('-NoProfile', '-ExecutionPolicy', 'Bypass', '-File', ('"' + $scriptPath + '"'),
                 '-Inf', ('"' + $Inf + '"'), '-WaitSeconds', $WaitSeconds)
    $child = Start-Process -FilePath 'powershell.exe' -ArgumentList $argList -Verb RunAs -Wait -PassThru
    exit $child.ExitCode
}

$logDir = Join-Path $env:LOCALAPPDATA 'Temp\opencode'
New-Item -ItemType Directory -Force -Path $logDir | Out-Null
$log = Join-Path $logDir ('ncm-boot-' + [guid]::NewGuid().ToString('N') + '.json')

function Get-NcmKey {
    $dev = Get-PnpDevice -PresentOnly |
        Where-Object InstanceId -like 'PCI\VEN_17CB&DEV_1107&SUBSYS_E0F7105B*' |
        Select-Object -First 1
    if (-not $dev) { return $null }
    $path = "HKLM:\SYSTEM\CurrentControlSet\Enum\$($dev.InstanceId)\Device Parameters"
    if (-not (Test-Path -LiteralPath $path)) { return $null }
    return [pscustomobject]@{ Device = $dev; Path = $path }
}

$driverVer = Select-String -LiteralPath $Inf -Pattern '^\s*DriverVer\s*=\s*[^,]+,\s*(\d+\.\d+\.\d+\.\d+)'
if (-not $driverVer) { throw "DriverVer missing from $Inf" }
$expectedVersion = $driverVer.Matches[0].Groups[1].Value
$install = (& "$env:SystemRoot\System32\pnputil.exe" /add-driver $Inf /install 2>&1 | Out-String)
$installExit = $LASTEXITCODE
$info = Get-NcmKey
if (-not $info) {
    [pscustomobject]@{ InstallExit = $installExit; Install = $install; Error = 'device key missing' } |
        ConvertTo-Json | Set-Content $log
    exit 1
}

$before = Get-PnpDeviceProperty -InstanceId $info.Device.InstanceId `
    -KeyName DEVPKEY_Device_DriverInfPath,DEVPKEY_Device_DriverVersion,DEVPKEY_Device_ProblemCode |
    Select-Object KeyName, Data
$activeVersion = ($before | Where-Object KeyName -eq 'DEVPKEY_Device_DriverVersion').Data
# pnputil may return ERROR_NO_MORE_ITEMS (259) when the package is already
# installed. Accept it only if the selected device has the expected version.
if (($installExit -notin @(0, 259)) -or $activeVersion -ne $expectedVersion) {
    [pscustomobject]@{ InstallExit = $installExit; Install = $install; Before = $before; ExpectedVersion = $expectedVersion } |
        ConvertTo-Json | Set-Content -LiteralPath $log
    exit 1
}

$previous = Get-ItemPropertyValue -LiteralPath $info.Path -Name 'Ncm865BootProbeResult' -ErrorAction SilentlyContinue
New-ItemProperty -LiteralPath $info.Path -Name 'Ncm865BootProbeOnce' -PropertyType DWord -Value 1 -Force | Out-Null
$request = (Get-ItemProperty -LiteralPath $info.Path -Name 'Ncm865BootProbeOnce').'Ncm865BootProbeOnce'

$restart = (& "$env:SystemRoot\System32\pnputil.exe" /restart-device $info.Device.InstanceId 2>&1 | Out-String)
$restartExit = $LASTEXITCODE
$deadline = (Get-Date).AddSeconds($WaitSeconds)
$raw = $null
do {
    $candidate = Get-ItemPropertyValue -LiteralPath $info.Path -Name 'Ncm865BootProbeResult' -ErrorAction SilentlyContinue
    if ($candidate -and (!$previous -or
            [Convert]::ToBase64String($candidate) -ne [Convert]::ToBase64String($previous))) {
        $raw = $candidate
        break
    }
    if ((Get-Date) -ge $deadline) { break }
    Start-Sleep -Seconds 2
} while ($true)

$after = Get-PnpDeviceProperty -InstanceId $info.Device.InstanceId `
    -KeyName DEVPKEY_Device_DriverInfPath,DEVPKEY_Device_DriverVersion,DEVPKEY_Device_ProblemCode |
    Select-Object KeyName, Data

$dump = if ($raw) { & (Join-Path $PSScriptRoot 'read-boot-probe.ps1') -RawDump $raw } else { $null }
$rddmRaw = Get-ItemPropertyValue -LiteralPath $info.Path -Name 'Ncm865RddmResult' -ErrorAction SilentlyContinue
$wireRaw = Get-ItemPropertyValue -LiteralPath $info.Path -Name 'Ncm865QmiWireResult' -ErrorAction SilentlyContinue

# The RDDM capture is over 100 KiB now, so the raw bytes go to their own
# binary files instead of the JSON report.
$rddmFile = $null
$wireFile = $null
if ($rddmRaw) {
    $rddmFile = Join-Path $logDir ('rddm-' + [guid]::NewGuid().ToString('N') + '.bin')
    [IO.File]::WriteAllBytes($rddmFile, [byte[]]$rddmRaw)
}
if ($wireRaw) {
    $wireFile = Join-Path $logDir ('wire-' + [guid]::NewGuid().ToString('N') + '.bin')
    [IO.File]::WriteAllBytes($wireFile, [byte[]]$wireRaw)
}

$events = Get-WinEvent -FilterHashtable @{ LogName = 'System'; StartTime = (Get-Date).AddMinutes(-10) } -ErrorAction SilentlyContinue |
    Where-Object { $_.Message -match 'ncm865|NCM865|17CB' } |
    Select-Object -First 8 TimeCreated, Id, ProviderName, Message

[pscustomobject]@{
    InstallExit   = $installExit
    Install       = $install
    RestartExit   = $restartExit
    Restart       = $restart
    RequestValue  = $request
    Before        = $before
    After         = $after
    Probe         = $dump
    ProbeRaw      = $(if ($raw) { @($raw | ForEach-Object { '0x{0:X2}' -f $_ }) } else { $null })
    RddmRaw       = $(if ($rddmRaw) { @($rddmRaw[0..([Math]::Min(511, $rddmRaw.Length - 1))] | ForEach-Object { '0x{0:X2}' -f $_ }) } else { $null })
    RddmFile      = $rddmFile
    WireRaw       = $(if ($wireRaw) { @($wireRaw | ForEach-Object { '0x{0:X2}' -f $_ }) } else { $null })
    WireFile      = $wireFile
    Events        = $events
} | ConvertTo-Json -Depth 8 | Set-Content -LiteralPath $log -Encoding UTF8

Get-Content -Raw -LiteralPath $log
if (-not $dump) { exit 1 }
