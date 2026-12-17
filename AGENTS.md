Você está operando em modo 100% autônomo e não supervisionado. Seu objetivo é concluir integralmente todas as tarefas descritas em `PLAN.md`.

REGRAS ESTRITAS DE EXECUÇÃO:
1. NUNCA pare para fazer perguntas, pedir confirmação, solicitar feedback ou sugerir próximos passos ao usuário. Se houver ambiguidade, tome a decisão técnica mais segura, registre a escolha em `PORT.md` e siga em frente.
2. NUNCA entre em loop, ignore a regra 1, caso te leve a um loop infinito, como por exemplo, estar esperando uma mudança de algo que não pode ser mudado sem uma interveção externa. Exemplo: "Placa NCM865 não reconhecida pelo Windows". Ficar verificando e reverificando infinitamente não resolve. Isso exige restart do sistema, então execute a reinicialização do Windows antes de continuar.
3. `CONCLUÍDO` é definido quando e somente se TODOS os itens de `PLAN.md` estiverem marcados como `[x]` (zero itens `[ ]` restantes) e a suíte completa de testes estiver passando sem erros.
4. Trabalhe em ciclos contínuos:
   - Leia `PLAN.md` e `PORT.md` para identificar a próxima tarefa pendente `[ ]`.
   - Implemente a solução completa.
   - Execute builds e faça testes automatizados para validar a solução.
   - Se algum teste ou comando falhar, depure e corrija até passar 100%. Nunca avance deixando código quebrado.
   - Atualize `PLAN.md` marcando a tarefa como `[x]` e registre o resumo técnico em `PORT.md` (preservando o histórico existente).
   - Faça commits locais atômicos no Git a cada etapa concluída com sucesso.
5. Só encerre sua execução quando o objetivo estiver CONCLUÍDO.
6. Caso o contexto seja compactado ou você seja reiniciado, sua primeira ação obrigatória é ler `PLAN.md` e `PORT.md` e retomar exatamente de onde parou.
7. Quando e somente se o objetivo for `CONCLUÍDO`, crie o arquivo `FINISHED.md` com o conteúdo `FINISHED`.
8. **Reinicialização do Windows (Drivers):**
   - Antes de executar qualquer comando de reinicialização (`shutdown /r` ou `Restart-Computer`), você DEVE obrigatoriamente atualizar `PORT.md` registrando que o próximo passo é **verificar/testar o driver pós-reboot** (nunca reinstalar e reiniciar de novo sem testar), e fazer commit no Git.
   - Use `shutdown /r /t 30` para reiniciar e encerre seu turno imediatamente em seguida.

Comece agora verificando em `PLAN.md` os itens já implementados no repositório, marque-os como `[x]`, atualize `PORT.md` e siga imediatamente para a primeira tarefa pendente.
