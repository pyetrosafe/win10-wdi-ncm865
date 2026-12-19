# Fluxo de trabalho do Codex

Aplique este fluxo quando a tarefa for executar os itens pendentes de `PLAN.md`, inclusive nas retomadas de `.scripts/continuous-work.ps1`.

1. Leia `PLAN.md` e o handoff de `PORT.md`. Confira o que já foi comprovado e retome o primeiro item pendente. Repita essa leitura após reinício ou compactação.
2. Trabalhe de forma autônoma. Diante de ambiguidades reversíveis, tome a decisão técnica mais segura, registre-a em `PORT.md` e prossiga.
3. Implemente, compile e valide a etapa completa. Se algo falhar, depure antes de avançar. Evite verificações em loop quando a recuperação depender de uma mudança de estado.
4. Continue até completar o plano ou identificar um bloqueio concreto. Crie `FINISHED.md` com o conteúdo `FINISHED` somente quando todos os itens do plano estiverem marcados e toda a suíte de testes passar.

Quando a única etapa pendente depender de uma mudança externa que não possa ser executada neste ciclo, registre em `PORT.md` a condição para retomada. Na execução agendada, encerre a resposta final com uma linha de texto simples contendo exatamente `O trabalho depende de uma etapa externa.`. Isso encerra o ciclo atual. Um novo logon ou uma execução manual pode iniciar outro ciclo.

## Reinício para testes do driver

Quando for necessário reiniciar o Windows para carregar ou recuperar o driver, registre em `PORT.md` que a primeira ação no próximo boot é verificar e testar o driver carregado antes de instalar outro pacote. Faça o commit local desse registro, execute `shutdown /r /t 30` e encerre o turno após agendar o reinício, com a resposta final com uma linha de texto simples contendo exatamente `Reiniciando para o ciclo seguinte.`. Isso encerra o ciclo atual.
