# Fluxo de trabalho do OpenCode

- Leia .codex/WORKFLOW.md antes de trabalhar neste repositório.
- Aplique o fluxo de execução autônoma quando a tarefa for retomar PLAN.md.
- Ao retomar o port, leia as primeiras 100 linhas de `PORT.md` para obter o estado atual. Consulte o restante apenas para investigar uma etapa específica.
- Trabalhe em ciclos curtos e determinísticos de edição C/WDK, compilação com `src/build.cmd`, empacotamento de teste quando pertinente e coleta de resultados em hardware.
- Mantenha as alterações pontuais. Registre questões que exijam investigação arquitetural ou análise mais longa no handoff de `PORT.md` para revisão.
