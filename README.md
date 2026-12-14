# win10-wdi-ncm865

Port de driver **WDI (Windows Driver Interface)** para o adaptador Wi-Fi **Qualcomm FastConnect 7800 / NCM865** (`PCI\VEN_17CB&DEV_1107&SUBSYS_E0F7105B`) no **Windows 10 x64 (build 19045)**.

Os pacotes oficiais recentes do fabricante (`qcwlan64.sys`) restringem a instalação no `.inf` ao Windows 11 (`build 22000+`). Este repositório documenta e implementa o port incremental para Windows 10, mantendo um histórico técnico detalhado e um fluxo de continuidade entre múltiplos agentes de IA.

---

## Estado Atual

O status executivo atualizado fica sempre no topo de [`PORT.md`](PORT.md) na seção `## Estado Executivo Atual (Handoff)`:

- **Versão atual:** `v0.100.0` compilada e testada offline; o último pacote validado em hardware é o `v0.99.4` — boot completo BHI/BHIe, 28 trocas QMI, canais WMI/HTT ativos, datapath configurado, scan passivo real e ciclo `vdev` (`start -> stop -> delete`) com reset limpo.
- **Próximo passo imediato:** montar `WMI_PEER_ASSOC_COMPLETE`, ligar os quadros 802.11 de autenticação/associação ao TX de gerenciamento, criar o TAL TX/RX WDI e só então instalar chaves e autorizar o peer.

---

## Estrutura do Repositório

| Caminho | Descrição |
| --- | --- |
| `pci.c`, `pci.h` | Identificação PCI, decodificação de BAR0 e localização de recursos traduzidos |
| `mhi.c`, `mhi.h` | Leitura de registradores MHI/BHI e controle de estado |
| `bhi.c`, `bhi.h`, `bhi_test.c` | Transferência de estágios BHI/BHIe e testes associados |
| `bootdma.c`, `bootdma.h` | Alocação e gerenciamento de *common buffers* DMA para boot |
| `bootimage.c`, `bootimage.h`, `firmware.c`, `firmware.h` | Preparação de segmentos e validação da imagem de firmware (`wlanfw20.mbn`) |
| `wdi/diagnostic.c`, `wdi/ncm865-diag.inf` | Miniport WDI e definição INF do pacote de diagnóstico/port |
| `build.cmd`, `package.cmd` | Scripts de compilação (MSVC x64 + WDK) e empacotamento/assinatura de teste |
| [`PORT.md`](PORT.md) | Diário técnico do port e seção `## Estado Executivo Atual (Handoff)` |
| [`AGENTS.md`](AGENTS.md) | Regras de execução e handoff para o **OpenCode** |
| [`.gemini/GEMINI.md`](.gemini/GEMINI.md) | Regras de arquitetura, economia de contexto e auditoria para o **Antigravity** |
| [`.scripts/rotate-agents.ps1`](.scripts/rotate-agents.ps1) | Script PowerShell de rotação automática de modelos entre OpenCode e Antigravity |

---

## Compilação e Empacotamento (Referência)

- **Compilar objetos e binário do driver:**
  ```cmd
  build.cmd
  ```
- **Empacotar e assinar para teste local (com certificado de desenvolvimento):**
  ```cmd
  package.cmd test <thumbprint>
  ```

---

## Fluxo Multi-Agente e Automação (`rotate-agents.ps1`)

O repositório adota uma ponte de continuidade leve para evitar perda de contexto entre sessões e estender a janela de trabalho sem estourar limites de tokens:

1. **Google Antigravity ([`.gemini/GEMINI.md`](.gemini/GEMINI.md)):** análise profunda de protocolos (BHI/BHIe, QMI, WMI, HTT, WDI), planejamento de etapas, revisão de código C/WDK e auditoria de privacidade do Git.
2. **OpenCode ([`AGENTS.md`](AGENTS.md)):** ciclos curtos e determinísticos de edição C/WDK, build (`build.cmd`), empacotamento (`package.cmd`), testes no hardware e atualização do handoff em [`PORT.md`](PORT.md).
3. **Rotação Automática de Modelos ([`.scripts/rotate-agents.ps1`](.scripts/rotate-agents.ps1)):**
   - Script criado através de conversa com o **Gemini**.
   - Orquestra uma fila de prioridade (`$ModelQueue`) alternando entre **OpenCode** (`opencode run --model ...`) e **Antigravity** (`agy -p ... --output-format text`), na seguinte ordem padrão:
     1. `OpenAI-Business` (`openai/gpt-6.1-terra`, cooldown de 300 min)
     2. `Google-AI-Plus` (`agy`, modelo padrão, cooldown de 300 min)
     3. `OpenCode-DeepSeek-Free` (`opencode/deepseek-v4.1-flash-free`, cooldown de 1440 min)
     4. `Nvidia-MiniMax-Unlimited` (`nvidia/minimaxai/minimax-m3.1-flash`, fallback sem limite)
   - Quando detecta esgotamento de cota ou *rate limit* (`$QuotaRegex`), grava o horário de cooldown em `.scripts/agent-cooldowns.json` e dispara automaticamente um **handoff de contexto** via `nvidia/minimaxai/minimax-m3.1-flash` (`Invoke-ContextHandoff`), usando `git status --short` e `git diff --stat` para atualizar `## Estado Executivo Atual (Handoff)` antes de acionar o próximo modelo.
   - Suporta execução única ou em loop contínuo (`-Continuous`, `-MaxCycles`) até encontrar a tag `[TASK_COMPLETE]`.

### Exemplo de uso do `rotate-agents.ps1`

```powershell
# Execução única (padrão)
.\.scripts\rotate-agents.ps1 -Prompt "Leia PORT.md e liste os próximos passos técnicos sem editar código."

# Execução contínua entre modelos até concluir a tarefa
.\.scripts\rotate-agents.ps1 -Prompt "Implemente a etapa descrita no Handoff e valide o build." -Continuous -MaxCycles 20
```

> **Nota:** mantenha `.scripts/agent-cooldowns.json` fora do controle de versão (via `.gitignore`).

---

## Regras Críticas de Hardware e Privacidade

- **Hardware / DMA:** nunca libere *common buffers* ou memória DMA antes de garantir reset seguro e drenagem do dispositivo.
- **Privacidade no Git:** nunca grave nem versione SSIDs reais, senhas/chaves PSK, endereços MAC, Instance IDs de máquina ou caminhos locais absolutos de máquina/usuário em código, logs ou documentação.

---

## Licença

Consulte [`LICENSE`](LICENSE) para detalhes de licenciamento.
