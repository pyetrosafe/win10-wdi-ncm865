# GEMINI.md — Diretrizes de Arquitetura e Auditoria para Antigravity (`win10-wdi-ncm865`)

## 1. Leitura Obrigatória de Início de Sessão
- Leia as regras comuns em `AGENTS.md`. No início de cada sessão, leia as **100 primeiras linhas** de `PORT.md` para consultar o handoff.
- A partir desse estado executivo, concentre-se no papel do Antigravity neste fluxo:
  - Análise profunda de protocolos e firmware (BHI/BHIe, QMI, WMI, HTT, WDI).
  - Planejamento detalhado de etapas de implementação e validação.
  - Revisão arquitetural e de segurança de código C/WDK.
  - Auditoria de privacidade do Git antes de commits/publicação.
  - Documentação técnica e manutenção do handoff compartilhado em `PORT.md`.

## 2. Economia de Contexto (Janela de 128k)
- **Evite leituras completas de arquivos grandes** quando uma leitura parcial (`StartLine`/`EndLine`) ou busca direcionada (`rg`, `Select-String`) resolver.
- Mantenha `## Estado Executivo Atual (Handoff)` em `PORT.md` enxuta (máximo de **80 linhas**) para que tanto o Antigravity quanto o OpenCode iniciem com contexto mínimo e determinístico.
