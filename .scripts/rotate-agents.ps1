[CmdletBinding()]
param(
    [Parameter(Mandatory = $true)]
    [string]$Prompt,

    [string]$HandoffFile = "PORT.md",
    [string]$StateFile = ".scripts/agent-cooldowns.json",
    [switch]$Continuous,
    [Alias("Thinking")]
    [switch]$ShowThinking,
    [int]$MaxCycles = 20
)

$ErrorActionPreference = "Continue"
[Console]::OutputEncoding = [System.Text.Encoding]::UTF8

# ==============================================================================
# CONFIGURAÇÃO DA FILA DE MODELOS (ajuste os IDs conforme 'opencode models')
# ==============================================================================
$ModelQueue = @(
    @{
        Name            = "OpenAI-Business"
        Tool            = "opencode"
        ModelId         = "openai/gpt-6.1-terra"
        CooldownMinutes = 300   # 5 horas (janela padrão)
        Effort          = ""
    },
    @{
        Name            = "Google-AI-Plus"
        Tool            = "agy"
        ModelId         = ""      # Usa o modelo padrão da conta AI Plus no agy
        CooldownMinutes = 300   # 5 horas
        Effort          = "medium"
    },
    # @{
    #     Name            = "Google-AI-Studio-Free"
    #     Tool            = "opencode"
    #     ModelId         = "google/gemini-3.8-flash"
    #     CooldownMinutes = 2     # Cooldown base para RPM/TPM (RPD calcula até 00:00 PT)
    #     Effort          = ""
    # },
    @{
        Name            = "OpenCode-DeepSeek-Free"
        Tool            = "opencode"
        ModelId         = "opencode/deepseek-v4.1-flash-free"
        CooldownMinutes = 1440    # 1 hora
        Effort          = ""
    },
    @{
        Name            = "Nvidia-MiniMax-Unlimited"
        Tool            = "opencode"
        ModelId         = "nvidia/minimaxai/minimax-m3.1-flash"
        CooldownMinutes = 0     # Sem limite (fallback final)
        Effort          = ""
    }
)

$HandoffModelId = "nvidia/minimaxai/minimax-m3.1-flash"

# Padrões que indicam esgotamento de cota ou rate limit
$QuotaRegex = "(?i)(usage limit|rate limit|quota exceeded|too many requests|\b429\b|insufficient_quota|limit reached|overloaded|capacity|RESOURCE_EXHAUSTED)"

# Padrões específicos do teto diário (RPD) da API do Google AI Studio
$GeminiDailyRegex = "(?i)(PerDay|GenerateRequestsPerDay|free_tier_requests.*day|quota.*per\s*day|\bRPD\b)"

# ==============================================================================
# GERENCIAMENTO DE ESTADO / COOLDOWN
# ==============================================================================
function Get-CooldownState {
    if (Test-Path $StateFile) {
        try {
            $raw = Get-Content -Path $StateFile -Raw -Encoding UTF8 | ConvertFrom-Json
            $map = @{}
            foreach ($prop in $raw.PSObject.Properties) {
                $map[$prop.Name] = [datetime]::Parse($prop.Value)
            }
            return $map
        }
        catch {
            Write-Warning "Arquivo de estado corrompido. Reiniciando cooldowns."
        }
    }
    return @{}
}

function Save-CooldownState {
    param([hashtable]$State)
    $dir = Split-Path -Parent $StateFile
    if ($dir -and -not (Test-Path $dir)) {
        New-Item -ItemType Directory -Path $dir -Force | Out-Null
    }
    $serializable = @{}
    foreach ($key in $State.Keys) {
        $serializable[$key] = $State[$key].ToString("o")
    }
    $serializable | ConvertTo-Json | Set-Content -Path $StateFile -Encoding UTF8
}

function Test-ProviderAvailable {
    param([string]$ProviderName, [hashtable]$State)
    if (-not $State.ContainsKey($ProviderName)) { return $true }
    $until = $State[$ProviderName]
    if ((Get-Date) -ge $until) {
        $State.Remove($ProviderName)
        Save-CooldownState -State $State
        return $true
    }
    return $false
}

function Get-QuotaCooldownUntil {
    param(
        [hashtable]$Provider,
        [string]$ErrorOutput
    )

    # Tratamento diferenciado para o Free Tier do Google AI Studio (RPM vs RPD)
    if ($Provider.Tool -eq "opencode" -and $Provider.ModelId -like "google/*") {
        if ($ErrorOutput -match $GeminiDailyRegex) {
            $ptZone = [System.TimeZoneInfo]::FindSystemTimeZoneById("Pacific Standard Time")
            $nowPt = [System.TimeZoneInfo]::ConvertTimeFromUtc((Get-Date).ToUniversalTime(), $ptZone)
            # Reseta às 00:00 PT + 2 minutos de margem de segurança
            $nextResetPt = $nowPt.Date.AddDays(1).AddMinutes(2)
            $resetUtc = [System.TimeZoneInfo]::ConvertTimeToUtc($nextResetPt, $ptZone)
            $localReset = $resetUtc.ToLocalTime()

            Write-Host "[QUOTA] Limite DIÁRIO (RPD) do Gemini atingido. Bloqueado até $($localReset.ToString('dd/MM HH:mm')) (00:00 PT)." -ForegroundColor Yellow
            return $localReset
        }

        Write-Host "[QUOTA] Limite por MINUTO (RPM/TPM) do Gemini atingido. Aplicando pausa de 2 minutos." -ForegroundColor Yellow
        return (Get-Date).AddMinutes(2)
    }

    if ($Provider.CooldownMinutes -gt 0) {
        return (Get-Date).AddMinutes($Provider.CooldownMinutes)
    }

    return $null
}

# ==============================================================================
# EXECUÇÃO EM TEMPO REAL (STREAMING SEM BUFFERING)
# ==============================================================================
function Invoke-AgentStep {
    param(
        [hashtable]$Provider,
        [string]$TaskPrompt
    )

    Write-Host "`n[$(Get-Date -Format 'HH:mm:ss')] >>> Executando com [$($Provider.Name)] ($($Provider.Tool))..." -ForegroundColor Cyan

    $capturedLines = [System.Collections.Generic.List[string]]::new()
    $exitCode = 0

    if ($Provider.Tool -eq "opencode") {
        # --thinking exibe o raciocínio do modelo (opcional via -ShowThinking); --print-logs exibe chamadas de ferramentas em tempo real
        $opencodeArgs = @("run", "--print-logs")
        if ($ShowThinking) {
            $opencodeArgs += "--thinking"
        }
        $opencodeArgs += @("--model", $Provider.ModelId, $TaskPrompt)

        & opencode @opencodeArgs 2>&1 | ForEach-Object {
            $line = $_.ToString()
            Write-Host $line
            $capturedLines.Add($line)
        }
        $exitCode = $LASTEXITCODE
    }
    elseif ($Provider.Tool -eq "agy") {
        $agyArgs = @("-p", $TaskPrompt, "--output-format", "text", "--dangerously-skip-permissions")
        if ($Provider.Effort) {
            $agyArgs += @("--effort", $Provider.Effort)
        }
        if ($Provider.ModelId) {
            $agyArgs += @("--model", $Provider.ModelId)
        }
        & agy @agyArgs 2>&1 | ForEach-Object {
            $line = $_.ToString()
            Write-Host $line
            $capturedLines.Add($line)
        }
        $exitCode = $LASTEXITCODE
    }

    $fullText = $capturedLines -join "`n"
    $isQuotaError = ($fullText -match $QuotaRegex)

    return @{
        ExitCode     = $exitCode
        Output       = $fullText
        IsQuotaError = $isQuotaError
    }
}

# ==============================================================================
# HANDOFF AUTOMÁTICO VIA NVIDIA MINIMAX-M3.1-FLASH
# ==============================================================================
function Invoke-ContextHandoff {
    param(
        [string]$FailedProviderName,
        [string]$OriginalPrompt
    )

    $gitStatus = (& git status --short 2>&1) -join "`n"
    if ([string]::IsNullOrWhiteSpace($gitStatus)) {
        Write-Host "[$(Get-Date -Format 'HH:mm:ss')] >>> Nenhuma alteração pendente no disco; pulando handoff." -ForegroundColor DarkGray
        return
    }

    Write-Host "`n[$(Get-Date -Format 'HH:mm:ss')] !!! Consolidando alterações de [$FailedProviderName] via MiniMax..." -ForegroundColor Yellow

    $gitDiffStat = (& git diff --stat 2>&1) -join "`n"

    $handoffPrompt = @"
O modelo [$FailedProviderName] atingiu o limite de cota no meio da seguinte tarefa:
"$OriginalPrompt"

Estado atual do Git:
$gitStatus

Resumo das alterações (git diff --stat):
$gitDiffStat

Sua tarefa exclusiva agora:
1. Leia apenas as primeiras 100 linhas de '$HandoffFile' e inspecione os arquivos modificados no git diff.
2. Atualize a seção '## Estado Executivo Atual (Handoff)' no topo de '$HandoffFile' descrevendo exatamente o que já foi alterado no código e qual é o próximo passo imediato para o próximo modelo continuar sem repetir trabalho.
3. NÃO execute builds pesados nem altere arquivos que não façam parte da documentação de handoff.
"@

    & opencode run --print-logs --model $HandoffModelId $handoffPrompt 2>&1 | ForEach-Object {
        Write-Host $_.ToString() -ForegroundColor DarkGray
    }
    Write-Host "[$(Get-Date -Format 'HH:mm:ss')] >>> Handoff salvo em '$HandoffFile'." -ForegroundColor Green
}

# ==============================================================================
# LOOP PRINCIPAL DE ROTAÇÃO
# ==============================================================================
$cooldowns = Get-CooldownState
$cycle = 0
$taskCompleted = $false

while (-not $taskCompleted -and $cycle -lt $MaxCycles) {
    $cycle++
    $executedInCycle = $false

    foreach ($provider in $ModelQueue) {
        if (-not (Test-ProviderAvailable -ProviderName $provider.Name -State $cooldowns)) {
            $remaining = [math]::Round(($cooldowns[$provider.Name] - (Get-Date)).TotalMinutes, 1)
            Write-Host "[SKIP] $($provider.Name) em cooldown (restam $remaining min)." -ForegroundColor DarkGray
            continue
        }

        $executedInCycle = $true

        $wrappedPrompt = @"
Leia primeiro a seção '## Estado Executivo Atual (Handoff)' de '$HandoffFile' para sincronizar o contexto.
Ao concluir completamente a tarefa abaixo, inclua a tag exata [TASK_COMPLETE] na última linha da sua resposta e atualize '$HandoffFile'.

Tarefa:
$Prompt
"@

        $result = Invoke-AgentStep -Provider $provider -TaskPrompt $wrappedPrompt

        if ($result.IsQuotaError) {
            $cooldownUntil = Get-QuotaCooldownUntil -Provider $provider -ErrorOutput $result.Output
            if ($null -ne $cooldownUntil) {
                $cooldowns[$provider.Name] = $cooldownUntil
                Save-CooldownState -State $cooldowns
            }
            Invoke-ContextHandoff -FailedProviderName $provider.Name -OriginalPrompt $Prompt
            continue
        }

        if ($result.Output -match "\[TASK_COMPLETE\]") {
            Write-Host "`n[SUCESSO] Tarefa concluída por [$($provider.Name)]." -ForegroundColor Green
            $taskCompleted = $true
            break
        }

        if (-not $Continuous) {
            Write-Host "`n[PAUSA] Execução única finalizada por [$($provider.Name)] (use -Continuous para rodar até [TASK_COMPLETE])." -ForegroundColor Cyan
            $taskCompleted = $true
            break
        }
    }

    if (-not $executedInCycle) {
        Write-Warning "Todos os provedores estão em cooldown. Aguardando 60 segundos..."
        Start-Sleep -Seconds 60
    }
}