[CmdletBinding(SupportsShouldProcess)]
param()

$ErrorActionPreference = 'Stop'
$ProjectPath = Split-Path -Parent $PSScriptRoot
$ScriptPath = Join-Path $PSScriptRoot 'continuous-work.ps1'
$TaskName = 'CodexDriverNCM865'
if (-not (Test-Path -LiteralPath $ScriptPath -PathType Leaf)) {
    throw "Script do Codex ausente: $ScriptPath"
}
$PowerShellArgs = '-NoExit -ExecutionPolicy Bypass -File "{0}"' -f $ScriptPath

# Usa Windows Terminal (wt.exe) se estiver instalado; caso contrário, usa o console padrão do PowerShell 5.1
if (Get-Command "wt.exe" -ErrorAction SilentlyContinue) {
    $WtPath = (Get-Command "wt.exe").Source
    $Action = New-ScheduledTaskAction `
        -Execute "$WtPath" `
        -Argument "powershell.exe $PowerShellArgs" `
        -WorkingDirectory $ProjectPath
} else {
    $Action = New-ScheduledTaskAction `
        -Execute "powershell.exe" `
        -Argument $PowerShellArgs `
        -WorkingDirectory $ProjectPath
}

$existing = Get-ScheduledTask -TaskPath '\' -TaskName $TaskName -ErrorAction SilentlyContinue
if ($existing) {
    if ($PSCmdlet.ShouldProcess($TaskName, 'Atualizar a ação da tarefa agendada')) {
        Set-ScheduledTask -TaskPath '\' -TaskName $TaskName -Action $Action
    }
    return
}

# Gatilho: Ao fazer logon (dispara logo após o AutoLogon entrar na área de trabalho)
$Trigger = New-ScheduledTaskTrigger -AtLogOn -User $env:USERNAME

# Principal: Roda na sessão visual do usuário COM privilégios de Admin (sem UAC)
$Principal = New-ScheduledTaskPrincipal `
    -UserId $env:USERNAME `
    -LogonType Interactive `
    -RunLevel Highest

# Configurações: Não mata a tarefa após 72h (padrão do Windows!) e permite rodar na bateria
$Settings = New-ScheduledTaskSettingsSet `
    -AllowStartIfOnBatteries `
    -DontStopIfGoingOnBatteries `
    -ExecutionTimeLimit (New-TimeSpan -Days 0) `
    -RestartCount 3 `
    -RestartInterval (New-TimeSpan -Minutes 1)

if ($PSCmdlet.ShouldProcess($TaskName, 'Registrar a tarefa agendada')) {
    Register-ScheduledTask `
        -TaskPath '\' `
        -TaskName $TaskName `
        -Action $Action `
        -Trigger $Trigger `
        -Principal $Principal `
        -Settings $Settings
}

# Para remover essa Tarefa do Agendador:
# Unregister-ScheduledTask -TaskName "CodexDriverNCM865" -Confirm:$false
