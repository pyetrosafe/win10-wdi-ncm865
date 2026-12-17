Verificar os arquivos do driver Qualcomm NCM865 para Windows 11 na pasta [do pacote original](<Qualcomm NCM865 WIFI Drivers_3.1.0.1430/>). O código do port para Windows 10 fica em [`src/`](src/). Usar as ferramentas MCP e as skills de engenharia reversa quando necessário.

Objetivo: Fazer a portabilidade do driver para Windows 10, totalmente funcional, listando e conectando nas redes Wi-Fi disponíveis.

Lista de subtarefas:

- [x] Detectar o dispositivo NCM865 no Windows 10.
- [x] Ativar o dispositivo no Windows 10, sem falhas ou erros.
- [x] Listar redes Wi-Fi disponíveis.
- [x] Conectar em uma rede Wi-fi disponível.
- [x] Acessar a internet através da rede Wi-Fi conectada.
- [ ] Otimizar a velocidade e a latência da NCM865 no Windows 10. Com tethering USB disponível, atingir pelo menos 90% da vazão de referência em cada direção e latências ociosa, sob download e sob upload iguais ou menores que as da referência. Com o tethering indisponível, atingir pelo menos 150 Mbps em cada direção e latência inferior a 50 ms nas três condições.

  **Protocolo de teste**

  1. Leia o handoff em [PORT.md](PORT.md). Confirme a versão instalada, a detecção da NCM865 sem erro de PnP, a varredura, a associação WPA2 e o acesso HTTPS pela própria placa. Use o [coletor de validação](src/tools/collect-ncm865-validation.ps1) com a instância PnP, o perfil Wi-Fi salvo e um caminho privado para o log. Registre banda, PHY e canal. A referência atual foi medida em 5 GHz, 802.11ac, canal 149.
  2. Identifique os adaptadores e seus índices com `Get-NetAdapter`. Quando o tethering USB estiver ativo, confirme que o telefone usa o mesmo ponto de acesso Wi-Fi do ensaio e que o USB tem acesso à internet. Mantenha as condições do rádio e a carga de fundo comparáveis. Faça os testes em sequência, alternando as interfaces entre rodadas.
  3. Use o [Speedtest Web](https://www.speedtest.net/) no navegador ou via Playwright, em modo **Multi**, no servidor **Life Tecnologia (Marília)**. Se esse servidor estiver indisponível, selecione outro e repita as duas interfaces nele. Use contextos separados do navegador para evitar o reaproveitamento de conexões. Confirme a rota para o endereço do servidor com `Find-NetRoute` e o endereço local das conexões de teste com `Get-NetTCPConnection`, cruzando-o com `Get-NetIPAddress`. Se precisar priorizar uma interface, salve as métricas e o estado de `AutomaticMetric`, ajuste a prioridade temporariamente e restaure a configuração em um bloco `finally`. Descarte rodadas cuja interface de saída não pôde ser comprovada.
  4. Na triagem, uma rodada por interface permite comparar versões. Para concluir o item, use a mediana de pelo menos três rodadas válidas por interface, feitas na mesma sessão de medição. Registre download e upload em Mbps e as três latências em ms. Calcule a razão NCM865/tethering separadamente para download e upload. Use a meta absoluta do primeiro parágrafo quando o tethering estiver indisponível e registre o motivo. A referência histórica serve para orientar a investigação.
  5. Para investigar o gargalo sem outro computador, meça o ping IPv4 até o gateway da NCM865 em repouso e durante transferências HTTPS, primeiro em download e depois em upload. Verifique a rota para o gateway e vincule as transferências à NCM865 pelo índice e IPv4 local. Registre latência mediana, P95 e sondas sem resposta. Use essas métricas para diagnosticar o caminho local e as medições do Speedtest Web para avaliar a meta.
  6. A cada alteração no driver, execute o build, a [suíte completa](README.md#compilar-e-testar) e a validação em hardware. Registre em `PORT.md` a versão, o servidor, o método, as medições e as pendências, mantendo capturas brutas e identificadores fora do Git. Faça commits locais por etapa. Marque o item apenas após cumprir a meta aplicável e confirmar que detecção, varredura, WPA2 e acesso à internet continuam funcionando.

  **Referência inicial.** Uma rodada do Speedtest Web no servidor Life Tecnologia (Marília) mediu 333,57 Mbps de download, 216,45 Mbps de upload e 4/89/167 ms de latência ociosa/sob download/sob upload pelo tethering USB. Na mesma sessão, a NCM865 v0.100.160 mediu 57,05/44,18 Mbps e 3/5/412 ms. Consulte [PORT.md](PORT.md) para as medições mais recentes.
