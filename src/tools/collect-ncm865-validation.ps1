param(
    [Parameter(Mandatory)][string]$DeviceInstanceId,
    [Parameter(Mandatory)][string]$Profile,
    [Parameter(Mandatory)][string]$LogPath,
    [string]$ReaderPath,
    [string]$ProbePath,
    [string]$StartupTask,
    [switch]$CheckOnce
)

$ErrorActionPreference = 'Stop'
if (!$ReaderPath) {
    $ReaderPath = Join-Path $PSScriptRoot 'read-scan-trace.exe'
    if (!(Test-Path -LiteralPath $ReaderPath -PathType Leaf)) {
        $ReaderPath = Join-Path (Split-Path -Parent $PSScriptRoot) 'build\read-scan-trace.exe'
    }
}
if (!$ProbePath) {
    $ProbePath = Join-Path $PSScriptRoot 'confirm-interface-internet.ps1'
}

function Record([string]$Line) {
    Add-Content -LiteralPath $LogPath -Value ((Get-Date).ToString('o') + ' ' + $Line)
}

try {
    $deadline = (Get-Date).AddMinutes(3)
    $adapter = $null
    do {
        $device = Get-PnpDevice -PresentOnly -InstanceId $DeviceInstanceId -ErrorAction SilentlyContinue
        if ($device -and $device.Status -eq 'OK' -and (Get-Service WlanSvc).Status -eq 'Running') {
            $network = Get-CimInstance Win32_NetworkAdapter | Where-Object PNPDeviceID -EQ $DeviceInstanceId |
                Select-Object -First 1
            if ($network -and $network.InterfaceIndex) {
                $adapter = Get-NetAdapter -InterfaceIndex $network.InterfaceIndex -ErrorAction SilentlyContinue
                if ($adapter) { break }
            }
        }
        if ($CheckOnce) { break }
        Start-Sleep -Seconds 8
    } while ((Get-Date) -lt $deadline)

    $version = $null
    if ($device) {
        $version = (Get-PnpDeviceProperty -InstanceId $device.InstanceId `
            -KeyName 'DEVPKEY_Device_DriverVersion' -ErrorAction SilentlyContinue).Data
    }
    $historical = $null
    $selectedVersion = $null
    if (!$device) {
        $historical = Get-PnpDevice -InstanceId $DeviceInstanceId -ErrorAction SilentlyContinue |
            Where-Object { $_.Present -eq $false } | Select-Object -First 1
        if ($historical) {
            $selectedVersion = (Get-PnpDeviceProperty -InstanceId $DeviceInstanceId `
                -KeyName 'DEVPKEY_Device_DriverVersion' -ErrorAction SilentlyContinue).Data
        }
    }
    Record "ready=$([bool]$adapter) present=$([bool]$device) pnp=$($device.Problem) version=$version historical-pnp=$($historical.Problem) selected-version=$selectedVersion"
    $key = "HKLM:\SYSTEM\CurrentControlSet\Enum\$DeviceInstanceId\Device Parameters"
    $deviceParameters = Get-Item -LiteralPath $key -ErrorAction SilentlyContinue
    $close = $null
    if ($deviceParameters) {
        try {
            $close = $deviceParameters.GetValue('Ncm865CloseRecord')
        } finally {
            $deviceParameters.Dispose()
        }
    }
    if ($close -is [byte[]] -and $close.Length -eq 24 -and [BitConverter]::ToUInt32($close, 8) -eq 1) {
        $time = [BitConverter]::ToInt64($close, 0)
        if ($time -gt 0 -and $time -le [DateTime]::MaxValue.ToFileTimeUtc()) {
            $started = [DateTime]::FromFileTimeUtc($time)
            $boot = (Get-CimInstance Win32_OperatingSystem).LastBootUpTime.ToUniversalTime()
            $phase = [BitConverter]::ToUInt32($close, 12)
            $status = [BitConverter]::ToUInt32($close, 16)
            $systemShutdown = [BitConverter]::ToUInt32($close, 20) -eq 1
            Record ('close-start={0:o} boot={1:o} phase={2} status=0x{3:x8} system-shutdown={4}' -f $started, $boot, $phase, $status, $systemShutdown)
        }
    }
    if (!$adapter) { exit 0 }

    $guid = ([guid]$adapter.InterfaceGuid).ToString('B')
    $state = & $ReaderPath --connected $guid $Profile
    $connected = $LASTEXITCODE -eq 0
    if (!$connected) {
        & $ReaderPath --host-wpp $guid | Where-Object {
            $_ -match '^(scan-result|scan-rejected|scan-reg-domain|scan-vht80|scan-vht80-restriction|scan-vht80-policy|scan-11d-probe|scan-11d-stop|scan-11d-last|scan-region-reply|scan-region-country|scan-region-vht80)\s'
        } |
            ForEach-Object { Record $_ }
        $visible = @(netsh wlan show networks "interface=$($adapter.Name)" | ForEach-Object {
            if ($_ -match '^\s*SSID\s+\d+\s*:\s*(.*)$') { $Matches[1] -ieq $Profile }
        }) -contains $true
        Record "target-visible=$visible"
        if ($visible) {
            & $ReaderPath --connect-wpp $guid $Profile | Where-Object {
                $_ -match '^(WlanConnect|connect-complete|htt-peer-event|station-key|station-authorize|tal-peer-stop|station-link-closed|station-peer-lost|station-tx-completed|station-tx-release|station-tx-prepare|station-tx-bank|station-tx-stats|station-ht20-sgi|tal-send)\b'
            } | ForEach-Object { Record $_ }
            $state = & $ReaderPath --connected $guid $Profile
            $connected = $LASTEXITCODE -eq 0
        }
    }
    Record $state
    if (!$connected) { exit 0 }

    $deadline = (Get-Date).AddSeconds(30)
    do {
        $config = Get-NetIPConfiguration -InterfaceIndex $adapter.ifIndex
        $address = $config.IPv4Address | Where-Object {
            $_.IPAddress -notlike '169.254.*' -and $_.AddressState -eq 'Preferred'
        } | Select-Object -First 1
        if ($address -and $config.IPv4DefaultGateway) { break }
        Start-Sleep -Seconds 3
    } while ((Get-Date) -lt $deadline)

    $state = & $ReaderPath --connected $guid $Profile
    $associated = $LASTEXITCODE -eq 0
    Record "post-address-wait-associated=$associated $state"
    $internet = $false
    if ($associated -and $address -and $config.IPv4DefaultGateway) {
        for ($sample = 1; $sample -le 2; $sample++) {
            $probe = & $ProbePath -InterfaceIndex $adapter.ifIndex
            $state = & $ReaderPath --connected $guid $Profile
            $associated = $LASTEXITCODE -eq 0
            $internet = $probe.interfaceHttps -and $associated
            Record "sample=$sample interface-https=$($probe.interfaceHttps) associated=$associated"
            if (!$internet) { break }
            if ($sample -eq 1) { Start-Sleep -Seconds 5 }
        }
    }
    Record "ipv4=$([bool]$address) gateway=$([bool]$config.IPv4DefaultGateway) interface-bound-https=$internet"
    if ($internet -and $StartupTask -and !$CheckOnce) {
        Unregister-ScheduledTask -TaskName $StartupTask -Confirm:$false
    }
} catch {
    Record ('collection-error=' + $_.Exception.GetType().Name)
    exit 1
}
