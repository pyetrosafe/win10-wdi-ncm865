# GEMINI.md — Diretrizes de Arquitetura e Auditoria para Antigravity (`win10-wdi-ncm865`)

## 1. Leitura Obrigatória de Início de Sessão
- No início de cada sessão, leia apenas as **100 primeiras linhas** de `PORT.md` para absorver a seção `## Estado Executivo Atual (Handoff)`.
- A partir desse estado executivo, concentre-se no papel do Antigravity neste fluxo:
  - Análise profunda de protocolos e firmware (BHI/BHIe, QMI, WMI, HTT, WDI).
  - Planejamento detalhado de etapas de implementação e validação.
  - Revisão arquitetural e de segurança de código C/WDK.
  - Auditoria de privacidade do Git antes de commits/publicação.
  - Documentação técnica e manutenção da ponte de handoff com o OpenCode (`AGENTS.md` e `PORT.md`).

## 2. Economia de Contexto (Janela de 128k)
- **Evite leituras completas de arquivos grandes** quando uma leitura parcial (`StartLine`/`EndLine`) ou busca direcionada (`rg`, `Select-String`) resolver.
- Mantenha `## Estado Executivo Atual (Handoff)` em `PORT.md` enxuta (máximo de **80 linhas**) para que tanto o Antigravity quanto o OpenCode iniciem com contexto mínimo e determinístico.

## 3. Regras Críticas de Hardware e Privacidade
- **Hardware / DMA:** Em toda revisão ou plano, exija reset seguro do dispositivo antes da liberação de buffers DMA.
- **Auditoria de Privacidade no Git:** Verifique continuamente que nenhum arquivo versionado contém SSIDs reais, senhas/chaves PSK, endereços MAC, Instance IDs específicos da máquina ou caminhos locais absolutos de máquina/usuário.
