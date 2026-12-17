param(
    [Parameter(Mandatory = $true)][string]$Inf,
    [int]$WaitSeconds = 120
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

Write-Host 'NCM865: teste persistente em andamento. Nao feche esta janela nem pressione Ctrl+C.'
Write-Host 'A instalacao, abertura e fechamento podem levar alguns minutos.'
$logDir = Join-Path $env:LOCALAPPDATA 'Temp\opencode'
New-Item -ItemType Directory -Force -Path $logDir | Out-Null
$log = Join-Path $logDir ('ncm-persistent-' + [guid]::NewGuid().ToString('N') + '.json')

function Get-NcmDevice {
    Get-PnpDevice -PresentOnly |
        Where-Object InstanceId -like 'PCI\VEN_17CB&DEV_1107&SUBSYS_E0F7105B*' |
        Select-Object -First 1
}

function Get-NcmKeyPath($dev) {
    if (-not $dev) { return $null }
    return "HKLM:\SYSTEM\CurrentControlSet\Enum\$($dev.InstanceId)\Device Parameters"
}

function Get-NcmProps($dev) {
    if (-not $dev) { return $null }
    Get-PnpDeviceProperty -InstanceId $dev.InstanceId `
        -KeyName DEVPKEY_Device_DriverInfPath,DEVPKEY_Device_DriverVersion,DEVPKEY_Device_ProblemCode |
        Select-Object KeyName, Data
}

$driverVer = Select-String -LiteralPath $Inf -Pattern '^\s*DriverVer\s*=\s*[^,]+,\s*(\d+\.\d+\.\d+\.\d+)'
if (-not $driverVer) { throw "DriverVer missing from $Inf" }
$expectedVersion = $driverVer.Matches[0].Groups[1].Value

$install = (& "$env:SystemRoot\System32\pnputil.exe" /add-driver $Inf /install 2>&1 | Out-String)
$installExit = $LASTEXITCODE
$dev = Get-NcmDevice
if (-not $dev) {
    [pscustomobject]@{ InstallExit = $installExit; Error = 'device missing' } |
        ConvertTo-Json | Set-Content -LiteralPath $log
    Get-Content -Raw -LiteralPath $log
    exit 1
}
$keyPath = Get-NcmKeyPath $dev
$before = Get-NcmProps $dev
$activeVersion = ($before | Where-Object KeyName -eq 'DEVPKEY_Device_DriverVersion').Data
if (($installExit -notin @(0, 259)) -or $activeVersion -ne $expectedVersion) {
    [pscustomobject]@{ InstallExit = $installExit; Before = $before; ExpectedVersion = $expectedVersion } |
        ConvertTo-Json | Set-Content -LiteralPath $log
    Get-Content -Raw -LiteralPath $log
    exit 1
}

# Clear close metrics from any previous run so we only read fresh evidence.
Remove-ItemProperty -LiteralPath $keyPath -Name 'Ncm865CloseMetrics' -ErrorAction SilentlyContinue
Remove-ItemProperty -LiteralPath $keyPath -Name 'Ncm865OpenMetrics' -ErrorAction SilentlyContinue
Remove-ItemProperty -LiteralPath $keyPath -Name 'Ncm865OidMetrics' -ErrorAction SilentlyContinue

Write-Host 'NCM865: reiniciando o adaptador (abertura persistente)...'
$restart = (& "$env:SystemRoot\System32\pnputil.exe" /restart-device $dev.InstanceId 2>&1 | Out-String)
$restartExit = $LASTEXITCODE
Start-Sleep -Seconds ([Math]::Min($WaitSeconds, 60))
$opened = Get-NcmProps $dev
$openMetrics = $null
$openRaw = Get-ItemPropertyValue -LiteralPath $keyPath -Name 'Ncm865OpenMetrics' -ErrorAction SilentlyContinue
if ($openRaw -is [byte[]] -and
    (($openRaw.Length -eq 12 -and [BitConverter]::ToUInt32($openRaw, 0) -eq 1) -or
     ($openRaw.Length -eq 40 -and [BitConverter]::ToUInt32($openRaw, 0) -eq 2) -or
     ($openRaw.Length -eq 64 -and [BitConverter]::ToUInt32($openRaw, 0) -eq 3) -or
     ($openRaw.Length -eq 76 -and [BitConverter]::ToUInt32($openRaw, 0) -eq 4) -or
     ($openRaw.Length -eq 84 -and [BitConverter]::ToUInt32($openRaw, 0) -eq 5) -or
     ($openRaw.Length -eq 92 -and [BitConverter]::ToUInt32($openRaw, 0) -eq 6))) {
    $openFields = [ordered]@{
        Stage = [BitConverter]::ToUInt32($openRaw, 4)
        Status = [BitConverter]::ToUInt32($openRaw, 8)
    }
    if ($openRaw.Length -ge 40) {
        $openFields.MhiStatus = '0x{0:X8}' -f [BitConverter]::ToUInt32($openRaw, 12)
        $openFields.CommandStatus = '0x{0:X8}' -f [BitConverter]::ToUInt32($openRaw, 16)
        $openFields.IpcrStatus = '0x{0:X8}' -f [BitConverter]::ToUInt32($openRaw, 20)
        $openFields.QmiStep = [BitConverter]::ToUInt32($openRaw, 24)
        $openFields.QmiReceived = [BitConverter]::ToUInt32($openRaw, 28)
        $openFields.RddmStatus = '0x{0:X8}' -f [BitConverter]::ToUInt32($openRaw, 32)
        $openFields.DiscardStatus = '0x{0:X8}' -f [BitConverter]::ToUInt32($openRaw, 36)
    }
    if ($openRaw.Length -ge 64) {
        $openFields.QmiSent = [BitConverter]::ToUInt32($openRaw, 40)
        $openFields.MemReady = [BitConverter]::ToUInt32($openRaw, 44)
        $openFields.AssertFound = [BitConverter]::ToUInt32($openRaw, 48)
        if ($openFields.AssertFound -eq 1) {
            $openFields.AssertFunction = '0x{0:X8}' -f [BitConverter]::ToUInt32($openRaw, 52)
            $openFields.AssertCaller = '0x{0:X8}' -f [BitConverter]::ToUInt32($openRaw, 56)
            $openFields.AssertLine = [BitConverter]::ToUInt32($openRaw, 60)
        }
    }
    if ($openRaw.Length -ge 76) {
        $openFields.MemAllocStatus = '0x{0:X8}' -f [BitConverter]::ToUInt32($openRaw, 64)
        $openFields.MemFailedRegion = [BitConverter]::ToUInt32($openRaw, 68)
        $openFields.MemAllocationFailure = [BitConverter]::ToUInt32($openRaw, 72)
    }
    if ($openRaw.Length -ge 84 -and [BitConverter]::ToUInt32($openRaw, 76)) {
        $openFields.InitialWlfwFailure = '0x{0:X8}' -f [BitConverter]::ToUInt32($openRaw, 76)
        $openFields.RetryResetStatus = '0x{0:X8}' -f [BitConverter]::ToUInt32($openRaw, 80)
    }
    if ($openRaw.Length -eq 92) {
        $openFields.InitialExecEnv = [BitConverter]::ToUInt32($openRaw, 84)
        $openFields.BootRecoveryStatus = '0x{0:X8}' -f [BitConverter]::ToUInt32($openRaw, 88)
    }
    $openMetrics = [pscustomobject]$openFields
}

Write-Host 'NCM865: desativando o adaptador (fechamento sincronizado)...'
Disable-PnpDevice -InstanceId $dev.InstanceId -Confirm:$false -ErrorAction Continue
Start-Sleep -Seconds 10
$disabled = Get-NcmDevice
$disabledProps = Get-NcmProps $disabled
$closeMetrics = $null
if ($disabled) {
    $raw = Get-ItemPropertyValue -LiteralPath $keyPath -Name 'Ncm865CloseMetrics' -ErrorAction SilentlyContinue
    if ($raw -is [byte[]] -and $raw.Length -eq 32) {
        # Scalars only; safe to publish without redaction.
        $closeMetrics = [pscustomobject]@{
            WorkerStatus = [BitConverter]::ToUInt32([byte[]]$raw, 0)
            JoinStatus = [BitConverter]::ToUInt32([byte[]]$raw, 4)
            ReleaseStatus = [BitConverter]::ToUInt32([byte[]]$raw, 8)
            StatsRevision = [BitConverter]::ToUInt32([byte[]]$raw, 12)
            Ce2Passes = [BitConverter]::ToUInt32([byte[]]$raw, 16)
            Ce2Completions = [BitConverter]::ToUInt32([byte[]]$raw, 20)
            Ce2Reposted = [BitConverter]::ToUInt32([byte[]]$raw, 24)
            BssIndicated = [BitConverter]::ToUInt32([byte[]]$raw, 28)
        }
    }
}

$oidMetrics = $null
$oidRaw = Get-ItemPropertyValue -LiteralPath $keyPath -Name 'Ncm865OidMetrics' -ErrorAction SilentlyContinue
if ($oidRaw -is [byte[]] -and
    (($oidRaw.Length -eq 24 -and [BitConverter]::ToUInt32($oidRaw, 0) -eq 2) -or
     ($oidRaw.Length -eq 28 -and [BitConverter]::ToUInt32($oidRaw, 0) -eq 3) -or
     ($oidRaw.Length -eq 36 -and [BitConverter]::ToUInt32($oidRaw, 0) -eq 4) -or
     ($oidRaw.Length -eq 60 -and [BitConverter]::ToUInt32($oidRaw, 0) -eq 5))) {
    $oidMetrics = [pscustomobject]@{
        CapabilitiesCalls = [BitConverter]::ToUInt32($oidRaw, 4)
        CapabilitiesStatus = '0x{0:X8}' -f [BitConverter]::ToUInt32($oidRaw, 8)
        FirstUnsupportedOid = '0x{0:X8}' -f [BitConverter]::ToUInt32($oidRaw, 12)
        TalInitStatus = '0x{0:X8}' -f [BitConverter]::ToUInt32($oidRaw, 16)
        TalApiRevision = [BitConverter]::ToUInt32($oidRaw, 20)
        TalStartCalls = $(if ($oidRaw.Length -ge 28) { [BitConverter]::ToUInt32($oidRaw, 24) })
        AdapterConfigStatus = $(if ($oidRaw.Length -ge 36) { '0x{0:X8}' -f [BitConverter]::ToUInt32($oidRaw, 28) })
        UnsupportedConfigTlv = $(if ($oidRaw.Length -ge 36) { '0x{0:X4}' -f [BitConverter]::ToUInt32($oidRaw, 32) })
        ResetOidCalls = $(if ($oidRaw.Length -eq 60) { [BitConverter]::ToUInt32($oidRaw, 36) })
        ResetOidStatus = $(if ($oidRaw.Length -eq 60) { '0x{0:X8}' -f [BitConverter]::ToUInt32($oidRaw, 40) })
        ResetRequestType = $(if ($oidRaw.Length -eq 60) { [BitConverter]::ToUInt32($oidRaw, 44) })
        ResetUnsupportedTlv = $(if ($oidRaw.Length -eq 60) { '0x{0:X4}' -f [BitConverter]::ToUInt32($oidRaw, 48) })
        ResetCompletionCalls = $(if ($oidRaw.Length -eq 60) { [BitConverter]::ToUInt32($oidRaw, 52) })
        ResetCompletionStatus = $(if ($oidRaw.Length -eq 60) { '0x{0:X8}' -f [BitConverter]::ToUInt32($oidRaw, 56) })
    }
}

Write-Host 'NCM865: reativando o adaptador...'
Enable-PnpDevice -InstanceId $dev.InstanceId -Confirm:$false -ErrorAction Continue
Start-Sleep -Seconds 10
$final = Get-NcmProps (Get-NcmDevice)

$probe = Get-ItemPropertyValue -LiteralPath $keyPath -Name 'Ncm865ProbeResult' -ErrorAction SilentlyContinue
$probeResult = if ($probe -and $probe.Length -ge 20) {
    [pscustomobject]@{
        BootStatus = [BitConverter]::ToUInt32([byte[]]$probe, 0)
        BhiOffset = [BitConverter]::ToUInt32([byte[]]$probe, 4)
        MajorVersion = [BitConverter]::ToUInt32([byte[]]$probe, 8)
        MinorVersion = [BitConverter]::ToUInt32([byte[]]$probe, 12)
        ExecEnv = [BitConverter]::ToUInt32([byte[]]$probe, 16)
    }
} else { $null }

[pscustomobject]@{
    InstallExit = $installExit
    RestartExit = $restartExit
    Before = $before
    Opened = $opened
    Disabled = $disabledProps
    OpenMetrics = $openMetrics
    CloseMetrics = $closeMetrics
    OidMetrics = $oidMetrics
    Final = $final
    ProbeResult = $probeResult
} | ConvertTo-Json -Depth 8 | Set-Content -LiteralPath $log -Encoding UTF8

Get-Content -Raw -LiteralPath $log
if (-not $closeMetrics) { exit 1 }
exit 0
