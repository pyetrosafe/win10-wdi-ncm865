param([string]$SessionId)

# Os arquivos do projeto ficam um nível acima de .scripts.
$ProjectPath = Split-Path -Parent $PSScriptRoot
Set-Location -LiteralPath $ProjectPath -ErrorAction Stop
$FinishedPath = Join-Path $ProjectPath 'FINISHED.md'
$LastMessagePath = Join-Path $ProjectPath 'last-message-codex-exec.txt'
$BlockedLine = 'O trabalho depende de uma etapa externa.'
$RestartLine = 'Reiniciando para o ciclo seguinte.'

# Impede o Windows de suspender enquanto o script roda
if (-not (Test-Path -LiteralPath $FinishedPath -PathType Leaf)) {
    if (-not $SessionId) {
        $sessionFile = Join-Path $PSScriptRoot 'codex-session.local'
        if (Test-Path -LiteralPath $sessionFile -PathType Leaf) {
            $SessionId = (Get-Content -LiteralPath $sessionFile -Raw).Trim()
        }
    }
    $parsedSession = [guid]::Empty
    if (-not [guid]::TryParse($SessionId, [ref]$parsedSession)) {
        throw 'Informe -SessionId ou salve um ID de sessao em .scripts/codex-session.local.'
    }
    $codexCommand = Get-Command codex.cmd, codex -ErrorAction SilentlyContinue | Select-Object -First 1
    if (-not $codexCommand) {
        throw 'Codex CLI não encontrado no PATH da conta da tarefa.'
    }
    powercfg /change standby-timeout-ac 0
}

function Wait-ForInternet {
    param (
        [int]$RetryIntervalSeconds = 10
    )

    $attempts = 0
    while ($true) {
        # Testa conexão real via TCP/443
        $connected = (Test-NetConnection -ComputerName "openai.com" -Port 443 -InformationLevel Quiet -WarningAction SilentlyContinue) -or
                     (Test-NetConnection -ComputerName "1.1.1.1" -Port 443 -InformationLevel Quiet -WarningAction SilentlyContinue)

        if ($connected) {
            return $true
        }

        $attempts++
        Write-Host "[$(Get-Date -Format 'HH:mm:ss')] Sem rede (verifique o Vínculo USB no Poco X3 Pro). Tentando em ${RetryIntervalSeconds}s..." -ForegroundColor Red

        # Se passar de ~1 minuto sem internet (6 tentativas), emite um bipe para avisar você
        if ($attempts -ge 6) {
            [console]::beep(800, 400)
        }

        # Se passar de ~5 minutos, encerra o Processo
        if ($attempts -ge 30) {
            return $false
        }

        Start-Sleep -Seconds $RetryIntervalSeconds
    }
}

$errors = 0
$loops = 0
while (-not (Test-Path -LiteralPath $FinishedPath -PathType Leaf)) {
    $loops++

    # Aguarda a rede antes de chamar o Codex
    if (-not (Wait-ForInternet -RetryIntervalSeconds 10)) {
        exit 1
    }

    Write-Host "[$(Get-Date -Format 'HH:mm:ss')] Rede OK! Iniciando/retomando ciclo do Codex..." -ForegroundColor Cyan

    if (Test-Path -LiteralPath $LastMessagePath -PathType Leaf) {
        Remove-Item -LiteralPath $LastMessagePath -ErrorAction Stop
    }

    # Como você está compilando/instalando driver, note o uso de danger-full-access se o Codex precisar rodar pnputil/devcon
    # Toda saída, pensamento, comandos, etc, incluindo erro, vão para saída 2
    & $codexCommand exec --dangerously-bypass-approvals-and-sandbox resume $SessionId `
        --output-last-message $LastMessagePath ` "Continue executando as tarefas pendentes de PLAN.md conforme AGENTS.md e .codex/WORKFLOW.md."
        # 1>$null  2>output.log

    if ($LASTEXITCODE -ne 0) {
        $errors++

        if ($errors -ge 5) {
            Write-Host "[$(Get-Date -Format 'HH:mm:ss')] Codex encerrou com erro 5x (código $LASTEXITCODE). Processo encerrado..." -ForegroundColor Yellow
            exit $LASTEXITCODE
        }

        Write-Host "[$(Get-Date -Format 'HH:mm:ss')] Codex encerrou com erro (código $LASTEXITCODE). Aguardando 30s antes de retomar..." -ForegroundColor Yellow
        Start-Sleep -Seconds 30
    } else {

        $errors = 0
        if (Test-Path -LiteralPath $FinishedPath -PathType Leaf) {
            break
        }

        if (Test-Path -LiteralPath $LastMessagePath -PathType Leaf) {
            $lastLine = Get-Content -Encoding utf8 -LiteralPath $LastMessagePath |
                Where-Object { $_.Trim() } | Select-Object -Last 1

            if ($lastLine -and $lastLine.Trim() -ceq $BlockedLine) {
                Write-Host $BlockedLine -ForegroundColor Yellow
                exit 0
            }

            if ($lastLine -and $lastLine.Trim() -ceq $RestartLine) {
                Write-Host $RestartLine -ForegroundColor Green
                exit 0
            }
        }

        if ($loops -ge 10) {
            Write-Host "[$(Get-Date -Format 'HH:mm:ss')] Codex executou em loop por 10x sem conseguir terminar. Processo encerrado..." -ForegroundColor Yellow
            exit 1
        }

        Start-Sleep -Seconds 10
    }
}

Write-Host "Todas as tarefas de PLAN.md foram concluídas!" -ForegroundColor Green
