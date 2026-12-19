# Regras comuns do projeto

- Abra o workspace pela raiz. O código e os scripts de build ficam em `src/`. O plano e o histórico ficam em `PLAN.md` e `PORT.md`.
- Ao trabalhar no port, comece pelo `PLAN.md` e pelo handoff no topo de `PORT.md`. Consulte o histórico apenas quando precisar de evidências de uma etapa anterior.
- Valide alterações no driver com o build e a suíte de testes. Teste na placa quando a etapa depender do hardware. Registre em `PORT.md` a versão, o que foi verificado e o que ficou pendente. Mantenha o handoff com até 80 linhas e acrescente os resultados ao histórico sem sobrescrevê-lo.
- Marque um item de `PLAN.md` como concluído somente quando houver evidência que cubra seu critério. Registre as etapas concluídas em commits locais separados por assunto.
- Libere memória DMA apenas após confirmar que o dispositivo deixou de usá-la, por drenagem e reset seguro quando aplicáveis.
- Mantenha o pacote original da Qualcomm, credenciais, identificadores reais de dispositivo e rede, caminhos locais de máquina e capturas brutas fora do Git. Registre somente evidências revisadas que preservem as métricas necessárias.
- Especificações do modem, consultar `MODEM_SPECS.md`, dados como modelo, número de série, IP, possivelmente usuário e senha do painel web.