# Repete o pedido de elevacao ate que o utilizador aprove.
#
# O dialogo do UAC expira sozinho ao fim de cerca de dois minutos, por isso
# o pedido e repetido. Cada tentativa fica registada num ficheiro de log
# para se saber quando o utilizador aprovou.
$ErrorActionPreference = 'Continue'

$installer = Join-Path $PSScriptRoot 'build\installer\NCM865 Wi-Fi Driver Installer.exe'
$logDir = Join-Path $env:LOCALAPPDATA 'Temp\opencode'
$log = Join-Path $logDir 'uac-loop.log'

function Write-Log([string]$text) {
    Add-Content -LiteralPath $log -Value ("{0:yyyy-MM-dd HH:mm:ss} {1}" -f (Get-Date), $text)
}

if (-not (Test-Path -LiteralPath $installer)) {
    Write-Log "instalador em falta: $installer"
    exit 1
}

Write-Log "loop iniciado"
for ($attempt = 1; $attempt -le 40; $attempt++) {
    $before = @(Get-ChildItem $logDir -Filter 'ncm-boot-*.json' -ErrorAction SilentlyContinue |
        Sort-Object LastWriteTime -Descending | Select-Object -First 1 -ExpandProperty Name)
    Write-Log "tentativa $attempt"
    try {
        $p = Start-Process -FilePath $installer -Verb RunAs -Wait -PassThru -ErrorAction Stop
        Write-Log "elevacao concluida, exit=$($p.ExitCode)"
        $after = @(Get-ChildItem $logDir -Filter 'ncm-boot-*.json' -ErrorAction SilentlyContinue |
            Sort-Object LastWriteTime -Descending | Select-Object -First 1 -ExpandProperty Name)
        if ($after.Count -gt 0 -and $after[0] -ne $before[0]) {
            Write-Log "nova sonda: $($after[0])"
            exit 0
        }
        Write-Log "sem sonda nova, a repetir"
    } catch {
        Write-Log "pedido recusado ou expirado: $($_.Exception.Message)"
    }
    Start-Sleep -Seconds 5
}
Write-Log "loop terminado sem aprovacao"
exit 1
