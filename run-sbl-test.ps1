param(
    [Parameter(Mandatory = $true)][string]$Inf,
    [int]$WaitSeconds = 30
)

$ErrorActionPreference = 'Continue'
$log = Join-Path $env:LOCALAPPDATA ('Temp\opencode\ncm-sbl-' + [guid]::NewGuid().ToString('N') + '.json')

function Get-NcmKey {
    $dev = Get-PnpDevice -PresentOnly | Where-Object InstanceId -like 'PCI\VEN_17CB&DEV_1107&SUBSYS_E0F7105B*' | Select-Object -First 1
    if (-not $dev) { return $null }
    $path = "HKLM:\SYSTEM\CurrentControlSet\Enum\$($dev.InstanceId)\Device Parameters"
    if (-not (Test-Path -LiteralPath $path)) { return $null }
    return [pscustomobject]@{ Device = $dev; Path = $path }
}

$install = (& "$env:SystemRoot\System32\pnputil.exe" /add-driver $Inf /install 2>&1 | Out-String)
$installExit = $LASTEXITCODE
$info = Get-NcmKey
if (-not $info) { [pscustomobject]@{ InstallExit = $installExit; Install = $install; Error = 'device key missing' } | ConvertTo-Json | Set-Content $log; exit 1 }

$before = Get-PnpDeviceProperty -InstanceId $info.Device.InstanceId -KeyName DEVPKEY_Device_DriverInfPath,DEVPKEY_Device_DriverVersion,DEVPKEY_Device_ProblemCode | Select-Object KeyName, Data

New-ItemProperty -LiteralPath $info.Path -Name 'Ncm865SblTransferOnce' -PropertyType DWord -Value 1 -Force | Out-Null
$request = (Get-ItemProperty -LiteralPath $info.Path -Name 'Ncm865SblTransferOnce').'Ncm865SblTransferOnce'

$restart = (& "$env:SystemRoot\System32\pnputil.exe" /restart-device $info.Device.InstanceId 2>&1 | Out-String)
$restartExit = $LASTEXITCODE
Start-Sleep -Seconds $WaitSeconds

$after = Get-PnpDeviceProperty -InstanceId $info.Device.InstanceId -KeyName DEVPKEY_Device_DriverInfPath,DEVPKEY_Device_DriverVersion,DEVPKEY_Device_ProblemCode | Select-Object KeyName, Data

function Read-Binary {
    param([string]$Name)
    try {
        $bytes = Get-ItemPropertyValue -LiteralPath $info.Path -Name $Name -ErrorAction Stop
        $values = @()
        for ($i = 0; $i + 4 -le $bytes.Length; $i += 4) { $values += ('0x{0:X8}' -f [BitConverter]::ToUInt32($bytes, $i)) }
        return $values
    } catch { return $null }
}

$events = Get-WinEvent -FilterHashtable @{ LogName = 'System'; StartTime = (Get-Date).AddMinutes(-5) } -ErrorAction SilentlyContinue |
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
    SblResult     = Read-Binary 'Ncm865SblTransferResult'
    ProbeResult   = Read-Binary 'Ncm865ProbeResult'
    TransferState = Read-Binary 'Ncm865TransferState'
    Events        = $events
} | ConvertTo-Json -Depth 6 | Set-Content -LiteralPath $log -Encoding UTF8
Get-Content -Raw -LiteralPath $log
