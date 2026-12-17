param(
    [Parameter(Mandatory)]
    [ValidateRange(1, [int]::MaxValue)]
    [int]$ServerId,

    [string]$SpeedtestPath = 'speedtest.exe',

    [ValidateRange(1, [int]::MaxValue)]
    [int]$ReferenceInterfaceIndex
)

$ErrorActionPreference = 'Stop'
$device = @(Get-PnpDevice -PresentOnly | Where-Object {
    $_.InstanceId -like 'PCI\VEN_17CB&DEV_1107*' -and $_.Status -eq 'OK'
})
if ($device.Count -ne 1) {
    throw 'Expected one present, healthy NCM865 PCIe device.'
}

$network = @(Get-CimInstance Win32_NetworkAdapter | Where-Object {
    $_.PNPDeviceID -eq $device[0].InstanceId -and $_.InterfaceIndex
})
if ($network.Count -ne 1) {
    throw 'Could not identify the NCM865 network interface.'
}

$index = $network[0].InterfaceIndex
$driverVersion = (Get-PnpDeviceProperty -InstanceId $device[0].InstanceId `
    -KeyName 'DEVPKEY_Device_DriverVersion').Data
$targets = [ordered]@{}
if ($PSBoundParameters.ContainsKey('ReferenceInterfaceIndex')) {
    if ($ReferenceInterfaceIndex -eq $index) {
        throw 'The reference must be a different interface from the NCM865.'
    }
    $targets[[string]$ReferenceInterfaceIndex] = $null
}
$targets[[string]$index] = $driverVersion

$addresses = @{}
foreach ($target in $targets.Keys) {
    $adapter = Get-NetAdapter -InterfaceIndex ([int]$target)
    $config = Get-NetIPConfiguration -InterfaceIndex ([int]$target)
    $address = @($config.IPv4Address | Where-Object {
        $_.AddressState -eq 'Preferred' -and $_.IPAddress -notlike '169.254.*'
    })
    if ($adapter.Status -ne 'Up' -or $address.Count -ne 1 -or !$config.IPv4DefaultGateway) {
        throw "Interface $target needs an active link, one preferred IPv4 address, and an IPv4 gateway."
    }
    $addresses[$target] = $address[0].IPAddress
}

function Measure-SpeedtestInterface([int]$InterfaceIndex, [string]$ip, $DriverVersion) {
    $json = & $SpeedtestPath "--ip=$ip" "--server-id=$ServerId" --format=json --progress=no
    if ($LASTEXITCODE -ne 0) {
        throw "Ookla Speedtest exited with code $LASTEXITCODE."
    }

    $test = ($json -join "`n") | ConvertFrom-Json
    if ($test.type -ne 'result' -or $test.interface.internalIp -ne $ip -or $test.server.id -ne $ServerId) {
        throw 'Speedtest did not confirm the bound IPv4 address and requested server.'
    }

    $values = [ordered]@{
        DownloadMbps = $test.download.bandwidth
        UploadMbps = $test.upload.bandwidth
        IdleLatencyMs = $test.ping.latency
        DownloadLatencyMs = $test.download.latency.iqm
        UploadLatencyMs = $test.upload.latency.iqm
    }
    foreach ($name in @($values.Keys)) {
        $value = $values[$name]
        if (($value -isnot [ValueType]) -or ($value -is [bool]) -or
            [double]::IsNaN($value) -or [double]::IsInfinity($value) -or $value -lt 0) {
            throw "Speedtest did not report a valid $name."
        }
    }

    # Machine-readable bandwidth is in bytes per second. Compare before rounding.
    $values.DownloadMbps /= 125000
    $values.UploadMbps /= 125000
    [pscustomobject]@{
        Timestamp = $test.timestamp
        DriverVersion = $driverVersion
        InterfaceIndex = $InterfaceIndex
        ServerId = $test.server.id
        ServerName = $test.server.name
        ServerLocation = $test.server.location
        DownloadMbps = $values.DownloadMbps
        UploadMbps = $values.UploadMbps
        IdleLatencyMs = $values.IdleLatencyMs
        DownloadLatencyMs = $values.DownloadLatencyMs
        UploadLatencyMs = $values.UploadLatencyMs
        MeetsTarget = $values.DownloadMbps -ge 300 -and $values.UploadMbps -ge 300 -and
            $values.IdleLatencyMs -lt 100 -and $values.DownloadLatencyMs -lt 100 -and
            $values.UploadLatencyMs -lt 100
    }
}

# Publish the pair only when both runs validated their source address and server.
$results = foreach ($target in $targets.Keys) {
    Measure-SpeedtestInterface ([int]$target) $addresses[$target] $targets[$target]
}
$results
