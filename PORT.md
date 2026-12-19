## Estado Executivo Atual (Handoff)

- **Versão preservada a pedido do usuário.** O Windows está usando v0.100.201.0, com hash conferido. Tag local v0.100.201 e ZIP de teste preservam o código e o pacote. A v202 aguarda validação. Priorizar assinatura para modo normal antes de retomar os ensaios.

- **v0.100.202 selecionada para o próximo boot.** O Windows solicitou reinício. Aguardar encerramento normal do CLI e dos processos Ghidra MCP antes de reiniciar. A primeira ação no próximo boot é verificar e testar o driver carregado antes de instalar outro pacote. Confirmar hash, PnP, varredura, WPA2 e HTTPS. Capturar station-vht-ampdu antes da conexão e comparar download, upload e latência com v201. Usar a referência vigente de METRICS.md se comparável.

- **v0.100.201 em hardware** com hash correspondente, PnP 0, cinco redes, WPA2 e HTTPS. NCM865 159,29/303,48 e 184,25/305,28 Mbps. USB 333,44/317,92 Mbps. Latência sob upload da placa de 216–217 ms.

- **v0.100.200 em hardware:** hash correspondente, PnP 0, uma rede, WPA2 e HTTPS. NCM865 205,73/247,81 Mbps e 3/6/179 ms, USB 339,42/321,65 Mbps e 11/105/157 ms. Sem perdas nas sondas ao gateway.

- **v0.100.199 em hardware:** hash correspondente, PnP 0, uma rede, WPA2 e HTTPS. HT20 SGI e SGI80 registrados. NCM865 208,48/228,09 Mbps e 3/6/223 ms, USB 337,90/319,53 Mbps e 4/97/173 ms.

- **v0.100.198 em hardware:** hash correspondente, PnP 0, uma rede, WPA2 e HTTPS. NCM865 173,33/230,34 Mbps e 3/5/178 ms, USB 335,10/320,88 Mbps e 4/108/171 ms. Consulta ativa sem redução da mediana até a primeira conclusão.

- **v0.100.197 em hardware:** hash correspondente, PnP 0, uma rede, WPA2 e HTTPS. NCM865 214,72/223,28 Mbps e 3/7/228 ms, USB 335,85/320,67 Mbps e 4/89/153 ms. Duas séries sem passagens ou esperas na fila TX acima de 50 ms.

- **v0.100.196 em hardware:** hash correspondente, PnP 0, uma rede, WPA2 e HTTPS. NCM865 54,58/232,78 Mbps e 3/12/182 ms, USB 338,06/319,98 Mbps e 4/113/186 ms. As 95 passagens TX acima de 50 ms sob carga não tiveram evento de drenagem em lote.

- **v0.100.195 em hardware:** hash correspondente, PnP 0, uma rede, WPA2 e HTTPS. Placa 287,94/230,12 Mbps e 3/19/211 ms. USB 335,47/321,31 Mbps e 4/109/164 ms. Atrasos TX também durante download.

- **v0.100.194 em hardware:** hash correspondente, PnP 0, uma rede, WPA2 e HTTPS. NCM865 106,84/212,37 e 152,30/213,58 Mbps, USB 335,45/321,03 Mbps. Upload abaixo da meta.

- **v0.100.193 em hardware:** hash correspondente, PnP 0, uma rede, WPA2 e HTTPS. Medianas de três rodadas NCM865 237,11/207,98 Mbps e 3/13/157 ms, USB 334,17/318,77 Mbps e 5/77/138 ms. Download variável.

- **v0.100.192 em hardware:** hash correspondente, PnP 0, uma rede visível, WPA2 e HTTPS. NCM865 66,95/209,62 Mbps e 3/10/275 ms. USB 337,85/319,74 Mbps e 5/116/119 ms. Sem evidência de benefício ao retirar SGI80.

- **v0.100.191 em hardware:** PnP 0, hash correspondente, cinco redes, WPA2 e HTTPS. NCM865 56,13/214,87 Mbps e 3/8/229 ms. USB 337,93/322,46 Mbps e 5/130/148 ms. Todos os descartes por repetição nas sondas tinham Retry.

- **v0.100.190 em hardware:** PnP 0, hash correspondente, cinco redes, WPA2 e HTTPS. NCM865 48,53/206,26 Mbps e 3/11/226 ms. USB 336,67/320,56 Mbps e 4/105/167 ms. A contagem de aceitação WDI coincidiu com a fila do TAL nas três fases.

- **v0.100.189 em hardware:** PnP 0, hash correspondente, cinco redes, WPA2 e HTTPS. NCM865 66,73/216,99 Mbps e 3/10/244 ms. USB 335,77/322,01 Mbps e 5/113/181 ms. Na sonda de download, 45.075 quadros entraram na fila TAL e 646 foram classificados como repetição.

- **v0.100.188 em hardware:** PnP 0, hash correspondente, quatro redes, WPA2 e HTTPS. NCM865 33,18/213,27 Mbps e 3/12/214 ms. USB 337,55/322,02 Mbps e 4/108/168 ms. A consulta adicional não demonstrou ganho de download.

- **v0.100.187 em hardware:** primeira conexão com PnP 0, hash correspondente, cinco redes, WPA2 e HTTPS. NCM865 48,83/215,75 Mbps e 3/10/243 ms. USB 336,16/320,85 Mbps e 4/113/150 ms. Todos os pings ao gateway responderam nas três fases.

- **v0.100.186 em hardware:** hash correspondente, PnP 0, quatro redes, WPA2 e HTTPS na primeira tentativa. NCM865 34,08/211,26 Mbps e 3/11/241 ms. USB 331,19/269,42 Mbps e 5/103/136 ms. Sob upload HTTPS, 1.515 de 2.225 passagens TX atingiram 56 quadros e 7 de 17 pings ao gateway ficaram sem resposta.

- **v0.100.185 validada após reconexão:** PnP 0, hash correspondente, cinco redes, WPA2 e HTTPS. NCM865 48,60/195,79 Mbps e 3/9/204 ms. USB 339,71/276,60 Mbps e 4/103/144 ms. Na sonda HTTPS de upload, 1.846 de 2.598 passagens TX atingiram 48 quadros.

- **v0.100.184 recuperada:** após reiniciar o Windows e depois o dispositivo, PnP 0, varredura, WPA2 e HTTPS passaram. Em Marília, 94,01/173,97 Mbps e 3/8/263 ms na NCM865, 328,50/233,19 Mbps e 5/32/165 ms no USB. A v0.100.169 retestada na sequência mediu 79,69/175,98 Mbps e 3/7/320 ms. A meta permanece aberta.

- **v0.100.183 validada em hardware:** hash correspondente, PnP 0, cinco redes, WPA2 em 802.11ac no canal 149 e HTTPS vinculado. O anel 0 concentrou todos os descritores elegíveis observados nas sondas. Speedtest Web Multi em Marília mediu 48,71/172,84 Mbps e 3/8/198 ms na placa e 336,97/320,59 Mbps e 5/62/170 ms no USB. A meta permanece aberta.

- **v0.100.182 recuperou a conexão:** hash correspondente, PnP 0, cinco redes, WPA2 em 802.11ac no canal 149 e duas consultas HTTPS vinculadas. No Speedtest Web Multi em Life Tecnologia (Marília), NCM865 43,46/171,19 Mbps e 3/10/186 ms. USB 337,08/318,17 Mbps e 4/109/134 ms. A meta continua aberta.

- **v0.100.181 falhou na validação WPA2:** hash correspondente, PnP 0 e seis redes visíveis. A conexão caiu antes de obter HTTPS e a reconexão reproduziu a falha. O ETW registrou `0xC000009A` na indicação RX. O tethering USB estava ativo. A rodada pareada ficou pendente.

- **v0.100.180 validada em hardware:** hash correspondente, PnP 0, cinco redes, WPA2 em 802.11ac canal 149 e HTTPS vinculado. Na rodada pareada em Life Tecnologia (Marília), NCM865 50,97/165,51 Mbps e 3/11/241 ms. Tethering USB 338,78/318,01 Mbps e 5/94/156 ms. Saída comprovada por rota e TCP nas duas interfaces. A NCM865 atingiu 15,0% e 52,0% da referência e ficou acima dela em latência sob upload. O plano permanece aberto.

- **v0.100.179 validada em hardware:** hash correspondente, PnP 0, cinco redes, WPA2 em 802.11ac no canal 149 e duas sondas HTTPS vinculadas passaram. Life Tecnologia falhou no teste de latência. A alternativa Internet Way (Marília), pela NCM865, mediu 15,60/172,85 Mbps e 20/20/252 ms. A sonda HTTPS repetível mediu 61,02/108,62 Mbps. A redução do teto RX não demonstrou ganho. Tethering indisponível.

- **v0.100.178 validada em hardware:** hash correspondente, PnP 0, cinco redes e WPA2 em 802.11ac no canal 149 após reconexão ao perfil. HTTPS vinculado passou nas sondas. Speedtest Web Multi em Marília pela NCM865 mediu 34,29/123,30 Mbps e 14/24/15 ms. Dos 145.035 descritores elegíveis, 5.982 foram classificados como repetição e os 139.053 restantes entraram no TAL. A sonda HTTPS estimou 68,57/116,93 Mbps. Sem tethering. A vazão segue abaixo da meta.

- **v0.100.177 validada em hardware:** hash correspondente, PnP 0, varredura, cinco redes, WPA2 em 802.11ac no canal 149 e HTTPS. Speedtest Web em Marília mediu 49,65/120,02 Mbps e 14/40/18 ms. Houve 152.986 quadros em descritores elegíveis, 148.799 tentativas de entrega e 148.799 aceitos pela fila do TAL. A sonda HTTPS em outro destino estimou 68,58/109,77 Mbps. Tethering indisponível. A meta de vazão permanece aberta.

- **v0.100.176 validada em hardware:** hash correspondente, PnP 0, varredura, WPA2 em 802.11ac no canal 149 e HTTPS. Firmware informou expoente 7 e o driver anunciou 3, com SGI80 e mapas do AP 0xfffa nos dois sentidos. Speedtest Web em Marília mediu 29,41/136,74 Mbps e 14/26/17 ms. A sonda HTTPS pela placa mediu cerca de 68,84/116,43 Mbps, próxima à versão anterior. Tethering USB indisponível. A meta de latência passou nesta rodada e a vazão ficou abaixo do mínimo.

- **v0.100.175 validada em hardware:** hash correspondente, PnP 0, varredura, WPA2 em 802.11ac no canal 149 e HTTPS pela placa. AP anunciou RX/TX 0xfffa, SGI80 foi habilitado e expoente A-MPDU 4 anunciado. Speedtest Web Multi em Marília pela NCM865 mediu 22,11/152,26 Mbps e 11/19/20 ms. A sonda HTTPS em outro destino mediu cerca de 68,95/116,78 Mbps agregados. A latência passou na rodada Web e o download permanece abaixo da meta.

- **v0.100.174 validada em hardware:** hash correspondente, PnP 0, varredura, WPA2 em 802.11ac no canal 149 e HTTPS pela NCM865. Firmware informou expoente 7, driver anunciou 4 e habilitou SGI80. Duas rodadas em Marília pela NCM865 mediram 24,03/145,03 e 19,41/150,87 Mbps, com latências de 14/20/19 e 14/18/18 ms. O ping mediano ao modem sob upload foi 6 e 8 ms. Sem tethering. A meta de latência passou nestas duas rodadas, enquanto o download ficou abaixo do mínimo.

- **v0.100.173 validada em hardware:** PnP 0, hash correspondente, varredura, cinco redes, WPA2 em 802.11ac no canal 149 e HTTPS pela placa. Speedtest Web Multi em Marília pela NCM865 mediu 74,60/159,62 Mbps e latências de 3/6/265 ms. Ping ao modem sob upload: mediana/P95 de 280/428 ms e 12/21 respostas. Na coleta completa, a espera do quadro mais antigo de cada lote no TAL teve mediana/P95 de 0,073/2,417 ms. A meta segue aberta.

- **v0.100.172 validada em hardware:** hash correspondente, PnP 0, varredura, cinco redes, WPA2 em 802.11ac no canal 149 e HTTPS pela placa. No Speedtest Web em Marília, a restauração mediu 57,17/171,32 Mbps e latências de 3/9/230 ms. Durante upload, ping ao modem com mediana/P95 de 231/363 ms e 10/16 respostas. Uma rodada sem tethering. A meta segue aberta.

- **v0.100.171 validada em hardware:** PnP 0, hash correspondente, cinco redes listadas, WPA2 em 802.11ac no canal 149 e HTTPS vinculado passaram. A rodada com espaçamento TX mediu 79,74/135,56 Mbps e latências ociosa/download/upload de 3/6/305 ms. O ping mediano sob upload foi de 323 ms ao modem e 332 ms ao destino público. Um ensaio sem tethering. A meta segue aberta.

- **v0.100.170 validada em hardware:** PnP 0 no boot, hash correspondente, cinco redes, WPA2 em 802.11ac no canal 149 e HTTPS pela placa. Speedtest Web Multi em Marília pela NCM865 mediu 116,42/179,50 Mbps e 3/8/253 ms. Sob upload, medianas ICMP de 239 ms até o modem e 248 ms até o destino externo. A meta segue aberta.

## Handoff anterior

- **v0.100.169 em hardware:** Código 10 na abertura etapa 3, IPCR `0xC0000185`, QMI etapa 4 e três respostas. Uma reinicialização PnP recuperou PnP 0 e QMI 28/28. Varredura, WPA2 e HTTPS passaram. ETW confirmou SGI80 e expoente A-MPDU 3. Duas rodadas sem QoS mediram 177,69/164,13 e 188,83/159,30 Mbps, com 259 e 254 ms sob upload. O teto temporário de 155 Mbps reduziu a mediana até o modem de 269 para 11 ms e a latência Web sob upload ficou em 223 ms. A regra foi removida. A meta de latência continua aberta.

- **v0.100.168 validada em hardware:** hash correspondente, PnP 0, varredura, WPA2 em 802.11ac no canal 149 e HTTPS pela placa. O firmware informou expoente A-MPDU 7 e o driver anunciou 3. Em Marília, a NCM865 mediu 116,63/173,95 Mbps e latências de 3/7/238 ms. Uma rodada sem tethering. A meta continua aberta.

- **v0.100.167 validada em hardware:** hash correspondente, PnP 0, varredura, associação WPA2-CCMP em 802.11ac no canal 149 e HTTPS pela NCM865. O firmware informou expoente A-MPDU 7 e o driver anunciou 2. Speedtest Web em Marília, pela NCM865, mediu 54,93/173,94 Mbps e latências de 3/8/229 ms. Sem tethering. A meta continua aberta.

- **v0.100.166 validada em hardware:** hash correspondente, PnP 0, cinco redes enumeradas e WPA2 em 802.11ac no canal 149. Duas consultas HTTPS vinculadas passaram. Speedtest Web em Marília pela NCM865 mediu 43,12/174,13 Mbps e latências de 3/8/267 ms. Sem tethering. A indicação passiva normal funcionou nesta sessão, mas esta rodada não mostrou ganho de download.

- **v0.100.165 validada em hardware:** hash correspondente, PnP 0, cinco redes enumeradas, WPA2 em 802.11ac no canal 149 e HTTPS pela placa. Speedtest Web em Marília pela NCM865 mediu 49,69/172,34 Mbps e latências ociosa/download/upload de 3/6/72 ms. Sem tethering nesta sessão. Na sonda de download, as 80.984 tentativas entraram na fila TAL, sem releituras do cursor de reposição. A meta continua aberta.

- **v0.100.164 validada em hardware:** hash correspondente, PnP 0, lista de cinco redes, WPA2 em 802.11ac no canal 149 e HTTPS pela placa. Em duas rodadas do Speedtest Web em Marília, download de 31,65 e 92,31 Mbps, upload de 176,20 e 174,96 Mbps e latências ociosa/download/upload de 3/7/268 e 3/6/252 ms. O rastreio da segunda rodada encontrou somente 2 lotes RX cheios em 36.892 passagens. Tethering indisponível. A meta de download e latência continua aberta.

- **v0.100.163 validada em hardware:** hash correspondente, PnP 0, lista de redes disponível, WPA2 em 802.11ac no canal 149 e HTTPS vinculado. Speedtest Web em Marília pelo Wi-Fi, modo Multi, mediu 65,43/121,72 Mbps e latências de 3/6/322 ms. Sem tethering na sessão. Sob upload HTTPS, 3.578 de 3.831 passagens TX atingiram 24 descritores. O ping ao modem teve medianas de 2/14/36 ms. O upload Web subiu e o download caiu frente à rodada da v0.100.162. O ganho global segue pendente.

- **v0.100.162 validada em hardware:** hash correspondente, PnP 0, varredura, WPA2 em 802.11ac no canal 149 e HTTPS pela placa. Speedtest Web em Marília pela própria NCM865, modo Multi, mediu 80,65/63,71 Mbps e latências de 3/5/378 ms. Tethering indisponível no teste. Sob upload HTTPS, 4.544 de 4.610 passagens TX usaram doze descritores. O ping ao modem teve medianas de 2/36/52 ms em repouso, download e upload. A meta continua aberta.

- **v0.100.161 validada em hardware:** hash correspondente, PnP 0, varredura, WPA2 em 802.11ac no canal 149 e HTTPS pela placa. Durante upload HTTPS, 4.554 das 4.588 passagens TX publicaram oito descritores, com mediana/P95 de 2,109/2,209 ms. O ping até o modem registrou medianas de 2/35/87 ms em repouso, download e upload. A v0.100.162 aumenta o lote de oito para doze com o mesmo anel de 16 entradas. O efeito na velocidade e na latência depende de medição em hardware.

- **Latência até o modem sob carga:** na NCM865, o ping IPv4 teve mediana de 2 ms em repouso, 25 ms sob download e 75 ms sob upload. Responderam 18/18, 15/17 e 10/17 sondas em uma rodada curta. O aumento já aparece no caminho até o modem. A coleta não distingue fila do driver, contenção do rádio, processamento do modem ou priorização de ICMP.

- **Speedtest Web pareado:** no mesmo servidor, NCM865 57,05/44,18 Mbps e latências ociosa/download/upload de 3/5/412 ms. Tethering USB 333,57/216,45 Mbps e 4/89/167 ms. O Wi-Fi atingiu 17,1% do download e 20,4% do upload da referência. As conexões TCP do teste confirmaram a interface de cada rodada. A prioridade automática do IPv4 foi restaurada. A meta de 90% segue aberta.

- **v0.100.160 validada em VHT80:** PnP 0, domínio BR, primária 149 e centro de 5775 MHz. O Windows associou em 802.11ac com WPA2-CCMP, recebeu IPv4 e passou em HTTPS vinculado à NCM865. Em cinco transferências pareadas de 4 MiB por direção, as medianas foram 44,45/42,61 Mbps na NCM865 e 162,30/98,59 Mbps no tethering USB (27%/43%). A meta de 90% de `PLAN.md` permanece aberta. O rastreio sob carga mostrou lotes RX de até 54 descritores e cursores TX iguais nas 158 amostras. Investigar a taxa PHY e o comportamento sob carga antes de ajustar o limite de drenagem.

- **Retomada do Codex validada em boot real:** após as duas simulações bem-sucedidas e o teste de erro com sessão ausente, a tarefa de produção disparou no logon e retomou a sessão do port. A conectividade do tethering USB persistiu nesse reinício.

- **Comparação pela própria interface:** duas sondas HTTPS de 4 MiB por direção, pelo mesmo ponto de presença da Cloudflare, mediram 53,92–70,02 Mbps de download e 35,93–36,58 Mbps de upload na NCM865 e 170,01–178,46 Mbps de download e 87,82–112,75 Mbps de upload no tethering USB. Cada socket foi vinculado ao índice e ao endereço local da interface. O script do Speedtest agora pode medir os dois adaptadores em sequência no mesmo servidor. O Speedtest CLI encontrou o servidor da referência e exigiu aceitação da licença para iniciar o ensaio. As três latências do Speedtest e a meta em `PLAN.md` seguem pendentes.

- **v0.100.152 em hardware:** PnP 0 no boot, WLFW 28/28 e Windows reconheceu suporte a 802.11ac. A varredura de 38 canais confirmou o bloco de 5 GHz restrito. A conexão WPA2-CCMP em 2,4 GHz passou em duas consultas HTTPS. As sondas de 4 MiB mediram 46,88/33,76 e 49,56/29,19 Mbps. Os 29 testes passaram.

- **v0.100.152 selecionada para reinício:** verificar e testar o driver efetivamente carregado após reiniciar, antes de qualquer nova instalação. Confirmar PnP, varredura, WPA2 e HTTPS. Verificar qual PHY e canal foram usados. Se o canal de 5 GHz continuar restrito, validar a associação pela alternativa de 2,4 GHz sem alterar a política do firmware.

- **v0.100.151 compilada e assinada:** o cadastro do ponto de acesso no firmware passou a aceitar o perfil VHT80 negociado. O resultado de associação informa 5 GHz e VHT ao Windows quando esse caminho é usado. Build WDK, catálogo e 29 testes passaram. A v0.100.147 segue ativa em 2,4 GHz.

- **v0.100.150 compilada e assinada:** a negociação 802.11 prepara capacidades VHT80 em 5 GHz e verifica a confirmação do ponto de acesso. Os caminhos ERP e HT20 mantêm o formato já validado. Build WDK, catálogo e 29 testes passaram. A v0.100.147 segue ativa em 2,4 GHz enquanto o cadastro do peer VHT é integrado.

- **v0.100.149 compilada e assinada:** a seleção WDI consegue avaliar um candidato WPA2-PSK em 5 GHz com VHT80 e manter a alternativa de 2,4 GHz se as regras do firmware restringirem o canal. A versão em uso continua sendo a v0.100.147. A ativação do VHT80 depende de completar a negociação de associação e o cadastro do peer.

- **v0.100.148 compilada e assinada:** o comando de configuração da estação passa pela validação regulatória do firmware e aceita preparar VHT80 apenas para blocos candidatos. As regras de radar, No-IR e uso interno continuam bloqueando a preparação. Build WDK, catálogo e 29 testes passaram. A v0.100.147 permanece ativa em 2,4 GHz.

- **v0.100.147 em hardware:** PnP 0 no boot e WLFW 28/28. Varredura, WPA2-CCMP e duas consultas HTTPS passaram. Cinco sondas de 4 MiB mediram 28,66 a 36,38 Mbps de download e 32,59 a 34,48 Mbps de upload. A espera de 200 microssegundos não demonstrou ganho. Os 29 testes passaram. A versão permanece ativa.

- **v0.100.147 selecionada para reinício:** após reiniciar, verificar e testar o driver efetivamente carregado antes de nova instalação. Confirmar PnP, varredura, WPA2 e HTTPS pela NCM865 e comparar as sondas de 4 MiB com a v0.100.146. A espera após uma passagem que recebeu dados foi reduzida para 200 microssegundos. Build WDK, catálogo assinado e 29 testes passaram.

## Histórico de abertura

- **v0.100.146 em hardware:** PnP 0 no primeiro boot, após recuperação interna do WLFW. Varredura antes da associação, WPA2 e duas consultas HTTPS passaram. As sondas de 4 MiB mediram 36,25/35,34 e 39,80/35,40 Mbps. Na terceira rodada, com ETW, nenhum lote RX atingiu 64 descritores. A versão permanece ativa.

- **v0.100.146 selecionada para reinício:** verificar e testar o driver efetivamente carregado após o reinício, antes de qualquer nova instalação. Confirmar PnP, varredura, WPA2 e HTTPS pela placa. Comparar duas sondas de 4 MiB com a v0.100.145. Se houver Código 10, ler a métrica de abertura antes de reiniciar o dispositivo.

- **v0.100.145 em hardware:** o boot manteve o endpoint visível, mas abriu com Código 10. Um reinício do dispositivo recuperou PnP 0. Varredura, WPA2-CCMP em 802.11n no canal 8 e duas sondas HTTPS passaram. A varredura confirmou primária 5640 MHz e centro 5610 MHz, classe regulatória restrita. Os 29 testes passaram. A versão segue ativa.

- **v0.100.145 selecionada para reinício:** verificar e testar o driver efetivamente carregado após o reinício, antes de qualquer instalação. Capturar `scan-vht80` para primária 5640 MHz e centro 5610 MHz e verificar a classificação regulatória. Confirmar PnP, varredura, WPA2 e HTTPS. Build WDK, catálogo assinado e 29 testes passaram.

- **v0.100.144 em hardware:** Código 10 (`0xC0000001`) após o boot, com PCIe presente. Um reinício do dispositivo recuperou PnP 0. Varredura, WPA2 e duas consultas HTTPS passaram. O ponto de acesso de 5 GHz anuncia 160 MHz, o que explica a ausência do evento de 80 MHz no parser anterior.

- **v0.100.144 selecionada para reinício:** após o reinício, verificar e testar o driver carregado antes de qualquer instalação. Confirmar detecção, varredura, WPA2 e HTTPS. Capturar o evento `scan-vht80` e conferir as frequências e a classe regulatória reportada para o canal de 5 GHz.

- **v0.100.144 compilada e assinada:** a varredura classifica cada bloco anunciado de 80 MHz em 5 GHz conforme os limites e as restrições informadas pelo firmware. Build WDK, catálogo e 29 testes passaram. O pacote está pronto para validar a classificação em hardware.

- **v0.100.143 compilada e assinada:** a varredura agora reconhece anúncios VHT de 80 MHz em 5 GHz e registra as frequências primária e central. Build WDK, leitor ETW, catálogo e 29 testes passaram. A v0.100.142 permanece ativa. A associação de 5 GHz ainda depende da configuração do rádio e da validação da política de canal.

- **v0.100.142 em hardware:** PnP 0 após reinício, rede visível, WPA2-CCMP, 802.11n no canal 8 e duas consultas HTTPS pela NCM865 confirmados. Nas duas sondas de 1 MiB, 18,41/27,31 e 30,97/26,80 Mbps. Em 4 MiB, o upload repetiu 34,66 Mbps e o download variou de 2,49 a 11,70 Mbps. A versão permanece ativa. O plano ainda exige desempenho e latência comparáveis ao Speedtest de referência.

- **v0.100.142 selecionada para reinício:** verificar e testar o driver efetivamente carregado após o reinício, antes de qualquer nova instalação. Confirmar detecção PCIe, varredura, WPA2 e duas sondas HTTPS pela NCM865. Comparar as transferências de 256 KiB e 1 MiB com a v0.100.140. Se a placa voltar a desaparecer do PCIe, registrar a condição sem repetir a troca de pacote.

- **v0.100.140 em hardware:** NCM865 reenumerada com PnP 0. Varredura, WPA2-CCMP em 802.11n no canal 8 e duas consultas HTTPS vinculadas passaram. As sondas mediram 0,82/0,16 Mbps em 256 KiB e 17,60/5,68 Mbps em 1 MiB. A CLI Ookla interrompeu a execução na solicitação de aceite e não produziu Speedtest.

- **Medição de desempenho pela NCM865:** o coletor Speedtest exige a presença da placa, confere o endereço IPv4 de origem e o servidor escolhido, e avalia os cinco limites do plano. A v0.100.140 continua selecionada. A placa segue ausente no mesmo boot de recuperação, então ainda não houve medição real.

- **v0.100.142 compilada e empacotada:** a transmissão em lote chega ao hardware para até oito quadros de dados já autorizados. Build WDK, assinatura, catálogo e 29 testes passaram. A NCM865 continua ausente do barramento PCIe após o reinício de recuperação. A v0.100.140 permanece selecionada para o primeiro teste quando o dispositivo voltar.

- **Reinício de recuperação:** o Windows voltou sem novo evento Kernel-Power 41, mas a NCM865 continua apenas como instância histórica. A ponte PCIe está presente e sem filhos. A v0.100.140 permanece selecionada e ainda não foi testada no hardware. Quando a placa voltar a enumerar, testar primeiro a versão carregada antes de trocar o pacote.

- **v0.100.141 compilada e empacotada:** fila de até oito quadros de dados no TAL após autorização WPA2, com conclusão individual e crédito devolvido por lote. A associação continua usando um crédito. Build WDK, assinatura, catálogo e 29 testes passaram. O pacote foi mantido localmente sem selecionar no Windows. A validação física depende da reenumeração da placa.

- **v0.100.140 ainda sem teste em hardware:** após o reinício o Wi-Fi consta apenas como instância histórica. A ponte PCIe está presente, sem filhos, e a nova detecção restrita à ponte não trouxe o endpoint de volta. Fazer um reinício de recuperação com o mesmo pacote. Após o reinício, verificar e testar o driver efetivamente carregado antes de qualquer troca, incluindo PnP, WPA2, HTTPS e desempenho. Se a placa continuar ausente, registrar a falha sem repetir a instalação ou entrar em ciclo de reinícios.

- **v0.100.140 selecionada:** após o reinício, verificar e testar o driver carregado antes de qualquer troca. Confirmar PnP, varredura, WPA2, 802.11n e HTTPS pela NCM865. Repetir as sondas de 256 KiB e 1 MiB. O worker atende a recepção de dados enquanto aguarda a conclusão de uma transmissão protegida. Build WDK, assinatura, catálogo e 29 testes passaram.

- **v0.100.139 em hardware:** PnP 0, varredura, WPA2, 802.11n e duas sondas HTTPS passaram. Com 256 KiB, 7,08/4,84 Mbps. Com 1 MiB, download de 10,14 Mbps e upload expirado à espera da resposta HTTP. Nesta rodada, o novo mapeamento PCIe não demonstrou ganho sobre a v0.100.138.

- **v0.100.139 selecionada:** após o reinício, verificar e testar o driver carregado antes de qualquer troca. Confirmar PnP, varredura, WPA2, 802.11n e HTTPS pela NCM865. Repetir as sondas de 256 KiB e 1 MiB. O caminho de dados reaproveita a janela MMIO da sessão. Build WDK, assinatura, catálogo e 29 testes passaram.

- **v0.100.138 em hardware:** PnP 0, varredura, 802.11n, WPA2 e duas sondas HTTPS passaram. Transferências HTTPS vinculadas à NCM865 mediram 11,39/5,36 Mbps com 256 KiB e 17,24/5,68 Mbps com 1 MiB. As duas medições incluem a abertura TCP/TLS e não são equivalentes ao Speedtest.

- **v0.100.138 selecionada:** após o reinício, verificar e testar o driver carregado antes de qualquer troca. Confirmar detecção, varredura, WPA2, 802.11n e HTTPS pela NCM865. Repetir o ensaio vinculado de 256 KiB e observar se a recepção em lotes melhora o desempenho. Build WDK, assinatura, catálogo e 29 testes passaram.

- **v0.100.137 em hardware:** PnP 0, varredura, 802.11n, WPA2 e duas sondas HTTPS passaram. A primeira sonda de 256 KiB deu 6,60 Mbps no download e expirou no upload. Na repetição, 7,35/4,82 Mbps. A abertura HTTPS com resposta vazia mediu 171 e 143 ms, incluindo TCP/TLS.

- **v0.100.137 selecionada:** após o reinício, verificar e testar a versão carregada antes de qualquer troca. Confirmar PnP, varredura, WPA2, 802.11n e HTTPS pela NCM865. Repetir a sonda vinculada à interface para medir o efeito de acordar o worker quando o Windows coloca um quadro na fila. Build WDK, pacote assinado, catálogo e 29 testes passaram.

- **v0.100.136 em hardware:** PnP 0, varredura e WPA2-CCMP confirmados. O Windows associou em 802.11n no canal 8. Com IPv4 e gateway, passaram duas sondas HTTPS pela própria placa. A transferência de 256 KiB mediu 6,13/4,35 Mbps. A abertura HTTPS com resposta vazia mediu 350 ms, incluindo TCP/TLS.

- **v0.100.136 selecionada:** após o reinício, verificar e testar a versão carregada antes de qualquer troca. Confirmar PnP, varredura, WPA2, PHY 802.11n e HTTPS pela NCM865. A versão trata a variante Native Wi-Fi em que o firmware remove QoS Control. A sonda de desempenho depende de HTTPS funcional. Build WDK, assinatura, catálogo e 29 testes passaram.

- **v0.100.135 em hardware:** PnP 0, varredura e WPA2-CCMP passaram. O Windows confirmou 802.11n, IPv4 e gateway. A sonda HTTPS pela NCM865 falhou e a transferência de desempenho abortou na abertura TCP, portanto a versão ficou sem medição de velocidade.

- **v0.100.135 selecionada:** após o reinício, verificar e testar a versão carregada antes de qualquer troca. Confirmar PnP, varredura, WPA2 e HTTPS pela NCM865, conferir o PHY de associação informado pelo Windows e repetir a sonda de 256 KiB da v0.100.134. A versão habilita HT20 em 2,4 GHz quando o ponto de acesso e a política WDI permitem. Build WDK, pacote assinado, catálogo e 29 testes passaram.

- **v0.100.134 em hardware:** PnP 0, varredura, WPA2-CCMP e duas sondas HTTPS pela placa confirmados. A mesma transferência curta de 256 KiB subiu de 0,76/0,28 para 7,45/3,85 Mbps. A rede anuncia 802.11ax em ambas as bandas, inclusive no canal 128 em 5 GHz. O port ainda associa apenas em 2,4 GHz legado. O próximo passo é atacar a serialização do TX e implementar a negociação de um modo de maior vazão com tratamento do canal DFS adequado à estação.

- **Desempenho reaberto, v0.100.134 selecionada:** após o reinício, verificar e testar o driver carregado antes de qualquer troca. Confirmar PnP, varredura, WPA2 e HTTPS pela placa. Comparar a mesma sonda vinculada à interface e o Speedtest com a linha de base. Build WDK, assinatura, catálogo e 29 testes passaram. O plano exige 300 Mbps de download e upload e latências abaixo de 100 ms.

- **Linha de base, v0.100.133:** Speedtest com 0,93/0,27 Mbps e latências de 1409/2191/4111 ms. O tethering USB registrou 337,43/316,11 Mbps e 5/87/64 ms. A sonda adicional de 256 KiB por HTTPS, com socket vinculado à NCM865, mediu 0,76/0,28 Mbps. Esse teste curto inclui abertura TCP/TLS e serve para comparação com a mesma sonda.

- **Concluído no Windows 10 Pro, build 19045:** o reinício de controle sem corte de energia voltou com PnP 0 e a mesma v0.100.133. O hash do miniport em execução corresponde ao do pacote assinado para teste. Varredura, WPA2-CCMP, IPv4, gateway e duas sondas HTTPS pela própria NCM865 passaram novamente. Os 29 testes automatizados passaram e os dois PLAN.md estão completos.

- **v0.100.133 validada em hardware:** Windows 10 detectou a NCM865 com PnP 0, encontrou a rede e concluiu WPA2-CCMP. A interface obteve IPv4 e gateway e passou em duas consultas DNS via HTTPS vinculadas à própria NCM865. A suíte completa de 29 testes voltou a passar. Os cinco itens dos dois PLAN.md estão verificados.

- **Reinício de controle com a v0.100.133:** detecção PCIe e conexão verificadas sem corte de energia e sem reinstalação. A validação comprova os reinícios observados nesta máquina. A causa da ausência PCIe observada nas versões anteriores permanece indeterminada.

- **v0.100.133 selecionada:** após o reinício, verificar e testar o driver carregado antes de qualquer troca. Confirmar presença PCIe, varredura, WPA2 estável e HTTPS pela NCM865. A associação informa ao firmware que o WPA2 ainda está pendente. Build WDK, assinatura, catálogo e 29 testes passaram.

- **v0.100.132 em hardware:** PnP 0, varredura e associação confirmadas. A resposta final recebeu HTT DROP. Entre a linha de base e o descarte, os contadores M4 e M4 duplicada subiram de 0 para 1. AST inválido e falha de busca EAPOL ficaram em zero. O Windows permaneceu desconectado.

- **v0.100.132 selecionada:** após o reinício, verificar e testar o driver carregado antes de qualquer troca. Confirmar presença PCIe, varredura, WPA2 estável e HTTPS pela NCM865. Se o descarte persistir, comparar os contadores TX DE anteriores à associação e posteriores à falha. Build WDK, assinatura, catálogo, leitor ETW e 29 testes passaram.

- **v0.100.131 em hardware:** PnP 0 após reinício normal, varredura e associação concluídas. A configuração explícita de Native Wi-Fi não resolveu o descarte da resposta final. O Windows permaneceu desconectado.

- **REA/Ghidra no Windows:** a configuração local do REA recebeu o caminho absoluto do JDK instalado. Uma nova instância do MCP abriu o binário original com Ghidra 12.2 e retornou resultados da busca por EAPOL.

- **v0.100.131 selecionada:** após o reinício, verificar e testar a versão carregada antes de qualquer troca. Confirmar presença PCIe, varredura, WPA2 estável e HTTPS pela NCM865. A versão configura explicitamente Native Wi-Fi para TX no vdev antes da associação. Build, assinatura, catálogo e 29 testes passaram.

- **v0.100.130 em hardware:** o reinício normal preservou PnP 0. A varredura e a associação passaram. A resposta final foi apresentada ao firmware com zero classes de chave instaladas e voltou a receber HTT DROP. A interface permaneceu desconectada.

- **v0.100.130 selecionada:** após o reinício, verificar e testar a versão carregada antes de qualquer troca. Confirmar presença PCIe, varredura, WPA2 estável e HTTPS pela NCM865. Conferir no evento de preparação quais classes de chave estavam instaladas ao enviar a resposta final. Build, assinatura, catálogo e 29 testes passaram.

- **v0.100.129 em hardware:** reinício normal com PnP 0, varredura e associação confirmadas. O firmware enviou Peer Map 2 e o perfil de transmissão confirmou busca ativa pelo índice. O primeiro envio foi aceito e as duas chaves foram confirmadas. A resposta final recebeu HTT DROP e o Windows permaneceu desconectado.

- **v0.100.129 selecionada:** após o reinício, verificar e testar a versão carregada antes de qualquer troca. Confirmar presença PCIe, varredura, WPA2 estável e HTTPS pela NCM865. O perfil de transmissão agora habilita a busca pelo índice quando o mapa do firmware fornece o AST. Build, assinatura, catálogo e 29 testes passaram.

- **v0.100.128 em hardware:** o reinício normal preservou PnP 0. A versão encontrou a rede, associou e confirmou a instalação das duas chaves. O firmware ainda descartou a resposta final do WPA2, encerrou-se a tentativa e não houve internet verificada pela placa.

- **v0.100.128 selecionada:** após o reinício, verificar e testar o driver carregado antes de qualquer nova instalação. Confirmar presença PCIe, versão, varredura, WPA2 estável e HTTPS pela NCM865. A versão usa o índice e o hash do ponto de acesso informados pelo firmware. Build, assinatura, catálogo e 29 testes passaram.

- **v0.100.127 em hardware:** PnP 0, rede encontrada e associação 802.11 concluída. O primeiro EAPOL foi aceito e o firmware confirmou as duas chaves. A resposta final voltou a receber HTT DROP e a interface permaneceu desconectada, sem tráfego IP verificado.

- **v0.100.127 selecionada:** após o reinício, confirmar a versão carregada e testar varredura, WPA2 e HTTPS. A v0.100.126 confirmou presença com PnP 0 e uma solicitação WDI explícita de isenção de cifragem, mas o firmware descartou a resposta final. A v0.100.127 usa Native Wi-Fi para essa resposta depois das duas confirmações de chave e preserva a condição de autorização. Build, assinatura, catálogo e 29 testes passaram.

- **v0.100.126 selecionada:** verificar a versão carregada após o reinício, testar WPA2 e HTTPS e observar a política de cifragem entregue pelo WDI para a resposta final. A v0.100.125 carregou com PnP 0, encontrou a rede e encerrou a tentativa logo após o descarte confirmado pelo firmware. A placa continuou desconectada. A v0.100.126 registra a política com o mesmo quadro, sem registrar seu conteúdo. Build, assinatura, catálogo e 29 testes passaram.

- **v0.100.125 selecionada:** verificar o driver carregado após o próximo reinício e testar varredura, WPA2, limpeza do peer e HTTPS. A versão encerra a tentativa ao receber o descarte definitivo da resposta final, após a devolução do buffer, e evita registrar autorização bem-sucedida quando o peer desaparece. A causa do descarte na v0.100.124 ainda não foi corrigida. Build, assinatura, catálogo e 29 testes passaram.

- **v0.100.124 em hardware:** a placa voltou sem corte de energia com PnP 0, encontrou a rede e instalou as duas chaves. O firmware ainda descartou a resposta final. Em teste direto, o Windows indicou conexão transitoriamente e a nova consulta após a espera por endereço confirmou a desconexão. Sem IPv4, gateway ou HTTPS pela NCM865. Os 29 testes passaram. A tarefa anterior de coleta não estava registrada nesta sessão, então a validação foi executada diretamente.

- **v0.100.124 selecionada:** verificar presença, confirmar a versão efetivamente carregada e testar varredura, WPA2 e HTTPS após o próximo reinício. A v0.100.123 reenumerou com PnP 0 em dois reinícios sem corte, sem registro temporal de fechamento e ainda sem conexão WPA2 estável. A nova versão anuncia metadados HTT de versão 2 e usa o layout correspondente nos descritores. Build, assinatura, catálogo e 29 testes passaram.

- **Primeiro reinício sem corte com v0.100.123 carregada:** o usuário confirmou a detecção pelo script e o Windows apresentou PnP 0. A coleta confirmou a v0.100.123, varredura e associação, com novo descarte da resposta WPA2 e ausência de IPv4, gateway e HTTPS. O registro temporal de fechamento não apareceu. As métricas antigas têm status zero, mas não têm horário para vincular ao reinício. Após o segundo reinício com o mesmo pacote, verificar presença, fechamento anterior e testar WPA2 e HTTPS na versão carregada.

- **v0.100.123 em hardware após corte de energia:** o reinício sem corte anterior não recuperou a placa. Após o usuário retirar a alimentação por cerca de 60 segundos, o endpoint voltou com PnP 0 e a v0.100.123 carregou. A varredura encontrou a rede e as duas chaves foram confirmadas. A resposta final ainda foi descartada e não houve IPv4, gateway ou HTTPS. Após o primeiro reinício com a v0.100.123 efetivamente carregada, verificar presença PCIe e registro de fechamento no boot anterior, confirmar a versão carregada e testar WPA2 e HTTPS antes de trocar o pacote.

- **Próximo boot com v0.100.123:** executar uma tentativa de reenumeração por reinício normal com o pacote já selecionado. Após o reinício, verificar a presença PCIe e testar a versão efetivamente carregada, incluindo WPA2 e HTTPS pela interface. Se continuar presente apenas no histórico, registrar a ausência sem repetir a instalação nem entrar em ciclo de reinícios.

- **v0.100.123 selecionada:** o reinício sem corte de energia da v0.100.122 deixou a NCM865 ausente do PCIe, sem registro de fechamento. A nova versão registra o callback de desligamento do NDIS para executar o fechamento normal em PASSIVE_LEVEL, com até três segundos de espera pelo worker. Build, assinatura, catálogo e 29 testes passaram. A nova varredura da ponte não recuperou o dispositivo. Ao reenumerar, confirmar e testar a versão carregada; depois comparar o registro de desligamento e a presença em reinícios consecutivos.

- **v0.100.122 após corte de energia:** o usuário confirmou 60 segundos sem alimentação. O Windows carregou a versão com PnP 0 e encontrou a rede. As duas chaves foram confirmadas, mas a resposta final retornou `HTT DROP`. A interface ficou sem IPv4, gateway e HTTPS. O coletor foi corrigido para tolerar ausência do registro de fechamento. Após o próximo reinício com o mesmo pacote, verificar a presença, registrar etapa e status do fechamento anterior, confirmar a versão carregada e testar WPA2 e HTTPS.

- **v0.100.122 selecionada:** após o reinício, verificar presença PCIe, versão carregada e testar WPA2 e HTTPS. A v0.100.121 carregou, encontrou a rede e confirmou as duas chaves antes da resposta final, que voltou a receber `HTT DROP`. Sem IPv4, gateway ou HTTPS. A nova versão registra horário, etapa de fechamento e status do reset para correlacionar com as detecções posteriores. Build, assinatura, catálogo e 29 testes passaram.

- **Detecção intermitente no PCIe:** MSI MAG X870E TOMAHAWK WIFI (MS-7E59), UEFI 2.A80. Nos boots sem Wi-Fi, a ponte PCIe está presente e sem filhos, enquanto o Bluetooth do módulo continua enumerado por USB. A v0.100.121 segue selecionada na instância histórica. As evidências localizam a ausência antes do carregamento do miniport nesse boot. O estado deixado no boot anterior, a inicialização PCIe pela UEFI e o hardware ainda precisam ser isolados. Validar a recuperação em vários reinícios e partidas a frio.

- **v0.100.121 após reinício:** o coletor registrou apenas a instância histórica com a versão selecionada. A ponte PCIe está presente e a nova detecção terminou com código 0, mas o endpoint Wi-Fi continua ausente. O teste da versão carregada permanece pendente até a reenumeração. O coletor continua habilitado.

- **v0.100.121 selecionada:** após o reboot, verificar a presença PCIe, confirmar a versão carregada e testar a conexão WPA2 e o HTTPS pela NCM865. Na v0.100.120, o teste físico confirmou a instalação individual antes da de grupo, mas a resposta final retornou `HTT DROP` antes da instalação da chave de grupo. A v0.100.121 aguarda as duas confirmações CCMP, mantendo o prazo de conexão e a condição de autorização. Build, assinatura, catálogo e 29 testes passaram.

- **Próxima inicialização:** verificar a presença PCIe e testar o driver carregado após o reinício manual. A ponte está presente e a nova detecção retornou sucesso, mas o endpoint segue ausente. O coletor agora distingue a instância histórica do dispositivo presente. Os 29 testes passaram.

- **Retomada:** consulta atual encontrou apenas a instância fantasma da NCM865 e nenhuma interface WLAN. A coleta automática executou após o boot; a v0.100.120 não tem teste físico confirmado. Conexão e internet permanecem pendentes; testar o driver carregado quando o endpoint PCIe retornar.

---

- **v0.100.119 em hardware:** após desligamento e nova inicialização, PnP 0, varredura e associação confirmadas. O descritor estendido foi publicado, mas o firmware retornou `HTT DROP` para a resposta final WPA2; não houve autorização, IPv4, gateway nem HTTPS pela interface. Build, assinatura, catálogo e 29 testes passaram. Investigar o estado e a configuração do peer antes do envio.
- **v0.100.120:** acrescenta rastreio da classe de chave, sem registrar índice ou conteúdo, para conferir a ordem real de instalação. Referência do ath12k documenta que o WCN7850 exige chave individual antes da chave de grupo; a ordem no teste anterior não foi observada. Build, assinatura, catálogo e 29 testes passaram. Pacote selecionado para o dispositivo; carregamento e teste físico pendentes.
- **Ajuste em preparação:** o descritor estendido usava um identificador físico fixo; agora deriva esse campo do identificador efetivo. Build e 29 testes passaram. Não há evidência de que esse valor explique o descarte observado nesta máquina; o teste físico permanece pendente.
- **Hardware após desligamento completo:** a NCM865 reapareceu com PnP 0 e carregou v0.100.118. A associação e a segurança WPA2 foram confirmadas; o WBM retornou `HTT DROP` para a resposta final no modo Native e também no modo Ethernet II. Não houve autorização do peer, endereço IPv4, gateway ou HTTPS pela interface. A captura detalhada confirmou os bancos e a conclusão de descarte.
- **v0.100.118 em hardware:** apesar da coleta anterior ter terminado sem a placa, esta inicialização confirmou a versão carregada. A conversão Ethernet II não resolveu o descarte da resposta final; o caminho requer descritor estendido e metadados HTT, implementados na v0.100.119.
- **Coleta PnP:** o coletor agora identifica o endpoint pelo ID de instância PnP e registra o problema e a versão mesmo sem interface WLAN. A tarefa reage a inicializações bem-sucedidas e a falhas de inicialização. A execução imediata confirmou ausência do endpoint. A v0.100.117 ainda aguarda teste em hardware.
- **v0.100.117:** o reinício durante a troca de pacote voltou com `0x9F`, subtipo 4, e a NCM865 ficou ausente do PCIe. O dump mostra `nwifi!Dot11BlockSend` durante a pausa, com reset 802.11 pendente. O TAL agora conclui todos os envios que aceitou, conforme a capacidade anunciada. Build, leitor ETW, assinatura, catálogo e 29 testes passaram. A correção ainda aguarda teste físico.
- **Reenumeração e v0.100.115 em hardware:** Código PnP 0, varredura e associação confirmadas. O Windows confirmou as duas instalações CCMP e registrou os eventos de conclusão da segurança e conexão. O firmware descartou a resposta final pelo caminho Native Wi‑Fi (`HTT DROP`). O driver encerrou a tentativa e a interface permaneceu sem gateway IPv4. A v0.100.116 está compilada, assinada e passou nos 29 testes.
- **Enumeração do módulo:** a função Bluetooth do WCN785x aparece em USB com estado OK. A ponte PCIe dedicada também aparece em estado OK, sem filhos. O rescan restrito à ponte retornou sucesso e a função Wi‑Fi continuou ausente. Isso delimita o bloqueio à enumeração PCIe do Wi‑Fi. A causa elétrica ou de firmware segue indeterminada.
- **Prova de internet:** o coletor fixa o índice da interface no socket Windows e o endereço IPv4 de origem. Exige duas consultas DNS sobre HTTPS bem-sucedidas, com a associação WPA2 conferida após cada uma. A sonda passou no controle por outra interface e recusou uma interface inexistente. A NCM865 continua ausente.
- **Próxima enumeração:** o PnPUtil classifica a v0.100.115 como o melhor pacote compatível com a instância histórica. O coletor foi atualizado para localizar o perfil WLAN salvo sem distinguir maiúsculas e minúsculas, preservando o nome exato que o Windows usa. A placa continua ausente.
- **v0.100.115:** a liberação de dados protegidos agora também aguarda uma resposta WMI do firmware após a solicitação de autorização. Build WDK, assinatura, catálogo e 29 testes passaram. Pacote no Driver Store. A NCM865 continua ausente e a resposta em hardware segue por validar.
- **v0.100.114:** encerra o vínculo quando o firmware confirma que o peer ativo foi removido do caminho de dados. Build WDK, leitor ETW, assinatura, catálogo e 29 testes passaram. O pacote está no Driver Store. Desde o reinício, o log Kernel-PnP não registrou inicialização, falha de inicialização ou remoção para o endpoint, que permanece ausente.
- **v0.100.113:** atende à exclusão de chaves CCMP solicitada pelo Windows e aceita vários índices de grupo distintos. A retirada da chave par a par encerra a conexão. Build WDK, assinatura, catálogo e 29 testes passaram. Pacote no Driver Store. Sem teste físico, pois o endpoint continua ausente.
- **v0.100.112:** o reset aplica o novo endereço somente depois de retirar a estação anterior do firmware. A lista multicast é limpa após o reset e os filtros retornam aos padrões quando solicitado pelo WDI. Build WDK, assinatura, catálogo e 29 testes passaram. Pacote no Driver Store. O último boot não registrou evento Kernel-Power 41, e a placa continua ausente do PCIe.
- **v0.100.111:** a confirmação assíncrona do WDI para excluir um peer deixa de bloquear a limpeza da conexão e a fila de comandos do firmware. O identificador fica reservado até a confirmação. Build WDK, assinatura, catálogo e 29 testes passaram. Pacote no Driver Store. A NCM865 ainda não reenumerou, então o efeito sobre o `0x9F` permanece sem confirmação física.
- **v0.100.110:** responde à consulta WDI de estatísticas com contadores observados por peer. Build WDK, assinatura, catálogo e 29 testes passaram. Pacote confirmado no Driver Store. Após o reinício autorizado, a ponte PCIe apareceu com estado OK e a coleta automática confirmou que o endpoint continuava ausente.
- **Retomada automática:** o coletor também é acionado pelo evento de inicialização PnP do endpoint, inclusive se ele aparecer com o Windows já iniciado. O filtro foi validado contra um evento histórico da própria placa. Ele continua verificando associação WPA2 e HTTPS pela interface.
- **v0.100.109:** recebe multicast seletivo segundo a lista do Windows. Build WDK, assinatura, catálogo e 29 testes passaram. A versão está no Driver Store. A seleção diferida para a instância histórica retornou `0xE0000217`. O binário registrado do serviço continua na v0.100.103 e o endpoint PCIe segue ausente. O coletor está armado para testar a versão que carregar após a enumeração.
- **Validação física automática:** o coletor local está agendado para as próximas inicializações. Ele verifica a presença da placa, usa o perfil WLAN existente e só atesta internet após uma consulta DNS via HTTPS com origem IPv4 na própria interface. A execução imediata confirmou ausência da placa. Nenhuma credencial foi gravada no repositório.
- **v0.100.108:** pacote assinado para TX/RX de dados após autorização WPA2. Build WDK, assinatura, catálogo e 29 testes passaram. A seleção histórica no Windows continua na v0.100.103 para testar a instalação de chaves separadamente. A NCM865 continua ausente do PCIe. Autenticação, cifragem de TX pelo hardware e internet ainda sem prova física.
- **v0.100.107:** o TAL anuncia a ocupação e a devolução do crédito da fila WDI, inclusive no cancelamento. Build, assinatura, catálogo e 29 testes passaram. O dump anterior mostrou `nwifi!Dot11BlockSend` durante a pausa com `OID_DOT11_RESET_REQUEST` pendente. A relação com o crédito da fila permanece hipótese até teste físico.
- **v0.100.106:** valida a recepção CCMP da associação ativa e recusa repetição por chave e classe de tráfego. Build, assinatura, catálogo e 29 testes passaram. O envio de dados ainda está restrito a EAPOL. Não houve teste físico desta versão.
- **v0.100.105:** recicla os buffers de RX com conferência de posse por descritor. Build, assinatura, catálogo e 29 testes passaram, incluindo três voltas do anel. A consulta PnP por ID PCI confirmou que o adaptador segue ausente. Sem validação de DMA em hardware.
- **v0.100.104:** pacote compilado, assinado e validado com 29 testes. O envio da última resposta WPA2 do host aguarda a confirmação da chave par a par. Após a conclusão do envio, o worker solicita a autorização do peer ao firmware. Sem validação física e sem tráfego IP confirmado.
- **v0.100.103 após reinício:** bugcheck `0x9F`, subtipo 4. A thread do PnP esperava a pausa de um filtro NDIS. A NCM865 ficou ausente do PCIe. A nova detecção e o reinício da ponte dedicada terminaram sem reenumerar o adaptador.
- **Varredura:** a v0.100.77 completou em 38 frequências e listou quatro redes com nome. A rede autorizada WPA2-Personal foi encontrada por comparação sem distinção de maiúsculas e minúsculas.
- **Conexão:** o serviço WLAN aceitou a solicitação com a v0.100.77. A tentativa terminou com evento 8002, razão 163851, interface desconectada, sem gateway e sem métrica do worker de associação. O perfil manual foi criado no armazenamento WLAN do Windows.
- **v0.100.80 em hardware:** código PnP 0, varredura preservada e OID de conexão aceito em 2447 MHz. A sonda expirou na etapa 3 (`WMI_VDEV_START`) com `0xC00000B5`.
- **v0.100.81 em hardware:** o reinício normal recuperou o PnP código 0 e a varredura após a falha WLFW. A métrica persistida avançou para a etapa 5, confirmando que a autenticação retornou sucesso e o pedido de associação expirou. O perfil manual estava ausente na consulta e a nova chamada WLAN retornou 87.
- **v0.100.82 em hardware:** PnP 0, `VDEV_START` confirmado, autenticação e associação 802.11 com status 0, AID recebido e um quadro EAPOL em REO. A sonda expirou durante a limpeza. O Windows permaneceu desconectado.
- **v0.100.83 em hardware:** a associação 802.11 voltou a obter AID. Um EAPOL físico foi convertido para o formato 802.11 aceito pelo TAL. `VDEV_DOWN` e `VDEV_STOP` retornaram sucesso, e `PEER_DELETE` expirou.
- **v0.100.84 em hardware:** instalação a quente, PnP 0. Duas tentativas confirmaram associação 802.11, cópia EAPOL, eventos HTT de map/unmap e limpeza WMI completa. A varredura permaneceu funcional entre tentativas.
- **v0.100.85 em hardware:** PnP 0, associação 802.11, EAPOL RX e varredura repetidos. Os dois ciclos confirmaram map/unmap HTT do mesmo peer e remoção WMI.
- **v0.100.86 em hardware:** PnP 0, associação 802.11 e limpeza WMI/HTT bem-sucedidas. A sonda TCL retornou `0xC0000182` antes de publicar um descritor.
- **v0.100.87 em hardware:** cursores TCL/WBM iniciais zero e sete bancos com `0x38`, que codifica a cifra OPEN no estado inicial. A versão recusou todos os bancos antes do envio.
- **v0.100.88 em hardware:** PnP 0, varredura e dois ciclos de associação física e limpeza concluídos. O banco Native Wi-Fi aceitou `0x483A`. TCL consumiu dois descritores EAPOL e WBM devolveu ambos com fonte firmware e código zero (`HAL_WBM_REL_HTT_TX_COMP_STATUS_OK`). O diagnóstico da versão só considera a fonte TQM como sucesso e retornou `0xC000023C`, embora a conclusão HTT seja válida. Build, assinatura, catálogo e 29 testes passaram.
- **v0.100.89 em hardware:** PnP 0, dois ciclos com associação 802.11, TX EAPOL confirmado pelo firmware e limpeza concluída. O TAL retornou `0xC000009A` ao preparar o EAPOL recebido.
- **v0.100.90 em hardware:** o reinício recuperou Código 0 e varredura. A sonda associou fisicamente e confirmou TX EAPOL e limpeza. O MDL entregue pelo pool não comportou o quadro de recepção de 131 bytes (`0xC0010016`).
- **v0.100.91 em hardware:** Código 0, varredura e duas associações de sonda. A preparação do NBL para 131 bytes, a conclusão TCL e a limpeza retornaram sucesso em ambas. A interface permaneceu desconectada.
- **v0.100.92 em hardware:** Código 0, duas associações de sonda, duas indicações EAPOL recolhidas pelo WDI e dois envios de sonda confirmados pelo firmware. Ambas as limpezas passaram. A interface permaneceu desconectada.
- **v0.100.93 em hardware:** Código 0, varredura e duas associações de sonda. WDI respondeu `NDIS_STATUS_PAUSED` à recepção quando o quadro foi classificado pelo peer, antes da notificação de associação.
- **v0.100.94 em hardware:** Código 0, varredura, associação física e indicação RX do peer com status zero após o `ASSOCIATION_RESULT`. A porta de dados continuou sem autorização e a sonda encerrou a conexão.
- **v0.100.95 em hardware:** Código 0, varredura, associação física, RX via TAL e envio de sonda via TCL confirmados. O WDI não forneceu um EAPOL de TX durante a janela de teste de 250 ms. A interface permaneceu desconectada.
- **v0.100.96 em hardware:** código PnP 0, uma associação de sonda, duas indicações EAPOL no mesmo peer com status zero e encerramento confirmado. O WDI não forneceu um EAPOL de saída nesse teste.
- **v0.100.97 em hardware:** Código 0, varredura, `CONNECT_COMPLETE=0`, evento WLAN 11001 de associação e 11010 de início de segurança WPA2. O Windows encerrou a tentativa por solicitação do host antes de gerar TX EAPOL. O peer e o vdev foram liberados.
- **v0.100.98 em hardware:** associação e recepção TAL confirmadas. O rastreio identificou `SET_PRIVACY_EXEMPTION_LIST` e `SET_RECEIVE_PACKET_FILTER` rejeitados pelo miniport durante o fluxo, além de `GET_STATISTICS`. O host encerrou a estação antes de fornecer TX EAPOL.
- **v0.100.99 em hardware:** reinício recuperou Código 0 e varredura. O WDI aceitou a exceção EAPOL. A máscara mais ampla de recepção durante a autenticação foi rejeitada. O filtro posterior somente dirigido foi aceito. O Windows encerrou a estação antes de produzir TX EAPOL.
- **v0.100.100 em hardware:** Código 0, varredura e associação confirmadas. A máscara rejeitada foi `0x0004000B`, que inclui gerenciamento em broadcast, dados dirigidos, multicast e broadcast. Sem TX EAPOL do Windows.
- **v0.100.101 em hardware:** após reiniciar, Código 0, varredura, associação e filtro `0x0004000B` confirmados. O Windows preparou três descritores de EAPOL, todos aceitos. Não chamou os handlers de agendamento antes de desconectar.
- **v0.100.102 em hardware:** Código 0. O Windows agendou dois quadros EAPOL. O firmware confirmou o primeiro TX, o ponto de acesso enviou a próxima mensagem e o WDI pediu duas instalações de chave com `0xE440001D`. O miniport retornou `NDIS_STATUS_NOT_SUPPORTED`.
- **v0.100.103:** encaminha o pedido CCMP da porta ao worker, exige confirmação WMI do peer e índice e evita que uma repetição da mesma chave reinicie o contador. Build WDK, leitor ETW, assinatura, catálogo e 29 testes passaram. SetupAPI preparou o pacote e ficou em `Query-remove` da v0.100.102.
- **Plano:** detecção, ativação e varredura verificadas. Associação e tráfego pela NCM865 seguem pendentes.
- **Próxima validação:** verificar as confirmações de instalação CCMP e o resultado da segurança WPA2 no Windows. A porta controlada ainda exige autorização e um caminho de dados protegido.

- **v0.100.74 em hardware:** atualização PnP a quente a partir da v0.100.65 concluída com código 0. A varredura registrou conclusão WMI e WLAN 20023 com status 0 e retornou três redes. A rede autorizada ficou ausente também na comparação sem distinção de maiúsculas e minúsculas.
- **v0.100.75 em hardware:** PnP informou reinício pendente e já apresentou a versão nova com código 0. O firmware percorreu 22 frequências de 2,4 e 5 GHz e concluiu a varredura. WLAN 20023 retornou status 0 e três redes. A rede autorizada ficou ausente na comparação sem distinção de maiúsculas e minúsculas.
- **v0.100.76 em hardware:** instalação a quente e código PnP 0. A varredura passiva concluiu nas 38 frequências de 2,4 e 5 GHz, incluindo DFS. A listagem mostrou nomes vazios, então a ausência de correspondência nessa versão não estabelece ausência da rede no rádio.
- **v0.100.77 compilada e assinada:** `CBSSEntry::GetIEBlobFromBeaconOrProbeReponse` do `WdiWiFi.sys` inicia os IEs no deslocamento 12 do conteúdo recebido. A indicação agora valida o quadro bruto e envia ao WDI o corpo a partir do byte 24. O parser de conexão lê o mesmo formato a partir do contêiner BSS. Build WDK, assinatura, catálogo e 29 scripts passaram.

- **v0.100.56 em hardware:** após desligamento completo e corte de alimentação, a NCM865 voltou ao PCIe. O Windows carregou a v0.100.56 com PnP código 0, QMI 28/28, abertura etapa 6 e sem retry WLFW. Uma chamada explícita a `WlanScan` retornou 0 e o cache WLAN passou a mostrar três redes. Interface desconectada e sem gateway.
- **v0.100.62 em hardware após UEFI Off → Auto:** a NCM865 voltou ao PCIe. O teste da v0.100.61 reproduziu Código 10 em `EXECENV=2` antes da abertura. A v0.100.62 foi instalada e permanece em Código 0. A varredura retornou `NDIS_STATUS_REQUEST_ABORTED` e zero redes, tanto durante o reinício PnP pendente quanto após encerrar o coletor e o utilitário. Não houve associação.
- **v0.100.60 em hardware:** após corte de alimentação, PCIe presente, PnP código 0, WLAN em execução, etapa de abertura 6 e QMI 28/28. A resposta imediata de scan segue o esquema `WDI_SCAN_RESULTS` do WDK 19041, mas a notificação ACM ainda retornou `NDIS_STATUS_REQUEST_ABORTED` e zero redes no cache.
- **v0.100.51–0.100.52 em hardware:** QMI 28/28, `MEM_READY=1`, abertura etapa 6/status 0, configuração WDI 0 e TAL iniciou. A primeira rejeição passou a `OID_WDI_TASK_CREATE_PORT` (`0xE440000C`). A v0.100.52 confirmou o mesmo ponto com janela de observação CE2 de 1 s na abertura normal. PnP código 10.
- **v0.100.57 após corte de alimentação:** o Windows carregou o binário da v0.100.57, com PCIe presente, PnP código 0 e WLAN AutoConfig em execução. Uma varredura explícita retornou a notificação de falha `0xC001000C` (`NDIS_STATUS_REQUEST_ABORTED`), com os dois rádios ativos e zero redes no cache. A atualização a quente para v0.100.59 expirou em `Query-remove`.
- **v0.100.54 em hardware:** a primeira abertura falhou em WLFW (`0xC0000185`). Após reativar, a abertura chegou à etapa 6 e o Windows apresentou uma interface WLAN com PnP código 0, desconectada, sem redes no cache e sem gateway. Create STA passou no caminho de inicialização; a exclusão em hardware ainda não foi comprovada.
- **v0.100.55–0.100.56:** a v0.100.55 tenta uma segunda alocação WLFW após reset confirmado. A atualização expirou em `Query-remove`. A v0.100.56 está compilada, assinada e no repositório de drivers. No teste pós-reinício, a NCM865 apareceu apenas como instância histórica (`CM_PROB_PHANTOM`), sem dispositivo PCIe presente para carregar o driver.
- **Pacote v0.100.30:** contadores após join registraram 400 lotes CE2, 14 conclusões e 14 repostagens no worker. Não comprova wrap, concorrência, falha de reset, indicação WDI ou tráfego.
- **Pacote v0.100.23:** evidência redigida validada: WMI INIT e ECHO pós-init 0; espera CE2 30.184 ms, 46 eventos, status 0 e ECHO confirmado. Start/stop/delete vdev individuais 0; o status agregado `0x103` é atribuído deliberadamente após o caminho de scan, não propagado do ciclo CE2. Não comprova serviço WDI, wrap nem conectividade.
- **Pacote v0.100.28:** teste físico Lifecycle no mesmo proprietário: DP/CE/HTT, WMI INIT/ECHO, scan e start/stop/delete vdev com status 0; espera CE2 30.172 ms, 43 eventos e ECHO confirmado. Worker IPCR e reset também concluíram no caminho normal; não há WDI persistente, associação ou tráfego.
- **Pacote v0.100.32:** abertura WDI persistente implementada: sem pedido de diagnóstico, o work item de abertura inicia boot QMI + WMI + worker IPCR/CE2 com indicações BSS, publica a sessão e conclui a abertura com sucesso; fechamento sincronizado faz join, grava métricas escalares em `Ncm865CloseMetrics`, libera DMA só após reset confirmado e completa. Worker libera rundown próprio no fim (remoção esperada). Build, assinatura e Inf2Cat sem erros; UAC cancelado duas vezes, sem teste físico.
- **Pacote v0.100.39:** banda 2,4 GHz e PHY ERP na resposta de capacidades. Em hardware, join/liberação 0; nenhum OID rejeitado, nenhuma conclusão CE2 nem indicação BSS.
- **Pacote v0.100.41:** inclui atributos de datapath PCI e registra chamadas de início do TAL. O `WdiWiFi.sys` local só copia esses atributos quando recebidos; `CTxMgr::Initialize` rejeita zero peers. Build, assinatura, Inf2Cat, teste do serializador e parser PowerShell passaram.
- **Pacote v0.100.43:** além da correção de 45 para 44 bytes no TLV de estação da v0.100.42, serializa pares de autenticação/cifra como dois `UINT32`, conforme as tabelas do `WdiWiFi.sys` local. Teste do serializador, build, assinatura e Inf2Cat passaram.
- **Comparação v0.100.45/v0.100.46:** com a arena única, a v0.100.45 enviou `RESPOND_MEM` e capturou a asserção de firmware na linha 2137; a alocação separada da v0.100.46 falhou no host antes do envio. A hipótese de efeito da alocação sobre a asserção segue sem teste conclusivo.
- **Pacote v0.100.27:** teste físico opt-in confirmou caminho normal das APIs de boot QMI e worker no work item de abertura WDI, join e reset/shutdown 0. Espera de 5 s não medida independentemente; cancelamento, falhas e concorrência não exercitados. Abertura continua falhando deliberadamente.
- **Fonte posterior à 0.100.20, não instalada:** validação da consistência do mapa TX IPCR integrada ao término QMI; `test-ipcrtx.cmd` e build passaram. Não prova posse DMA real nem autoriza retomada.
- **Teste físico v0.100.19:** caminho normal usou o reciclador IPCR com RP validado; não atingiu 256 eventos, portanto wrap, falhas de reset e remoção concorrente não foram testados. Ainda não há serviço contínuo.
- **Nota de leitura:** registros abaixo rotulados “fonte posterior não instalada” descrevem o estado anterior à instalação da 0.100.19; as alterações já constam no pacote testado, mas as limitações específicas de teste continuam válidas.
- **Teste offline posterior:** modelo combinado de eventos e posse TX passou por 1.000 avanços com wrap; não testa descritores, publicação DMA, MMIO, concorrência ou hardware.
- **Fonte posterior não instalada:** snapshot diagnóstico IPCR também guarda mapa dos buffers QMI TX e cursor de confirmação; build passou. Não cobre todo TX, não autoriza retomada e não foi testado diretamente.
- **Fonte posterior não instalada:** sonda valida RP IPCR (faixa e alinhamento) e falha em ponteiro inválido, em vez de tratá-lo como índice zero; teste unitário e build passaram. Pode falhar com writeback anômalo; sem teste físico.
- **Fonte posterior não instalada:** aritmética de avanço circular do anel de eventos IPCR passou em teste offline e é usada pela sonda para publicar WP/doorbell; publicação real não testada.
- **Fonte posterior não instalada:** sonda não lê nem republica RX IPCR com evento além do RP informado; comparação dos índices tem teste offline e build passou. Fluxo completo e hardware não testados.
- **Fonte posterior não instalada:** sonda aguarda conclusão TX antes de preparar próxima mensagem QMI, sem avançar script nem sobrescrever buffer ocupado; build e teste de disponibilidade passaram. Integração, timeout e hardware não testados.
- **Fonte posterior não instalada:** sonda não usa mais eventos especulativos além do RP; reciclagem foi integrada ao fluxo QMI, mas não testada em hardware.
- **Fonte posterior não instalada:** sonda bloqueia reutilização de buffer QMI TX até evento correspondente dentro do RP informado; eventos especulativos não liberam buffer. Teste offline e build passaram; pode interromper QMI com `STATUS_DEVICE_BUSY`, sem validação física.
- **Fonte posterior não instalada:** ledger TX IPCR com capacidade limitada, conclusão em ordem e reset explícito passou em `test-ipcrtx.cmd` e build. Não integrado aos descritores; não detecta conclusão antiga após reutilização nem substitui reciclagem do anel.
- **Fonte posterior não instalada:** conclusão QMI captura cursores, posse RX e mapa QMI TX IPCR, mas snapshot não autoriza retomada nem registra toda a posse TX. Reciclagem recém-integrada sem teste físico; sem serviço persistente.
- **Fonte posterior não instalada:** espera de EXECENV no reset verifica remoção a cada leitura e rejeita sentinela de falha; build e teste offline da guarda passaram, mas a espera alterada não foi exercitada diretamente.
- **Fonte posterior não instalada:** parada abandona leituras finais após falha do reset, timeout ou remoção já sinalizada, mantendo sentinelas e posse DMA; build e teste offline da guarda passaram. Caminho real e corrida de remoção não testados.
- **Fonte posterior não instalada:** `NcmOpen` adquire rundown antes de enfileirar a sonda e transfere-o ao worker; build passou. Remoção concorrente, vida do contexto e callback WDI não foram testados.
- **Fonte posterior não instalada:** máquina de estados restringe ordem MHI/QMI e reinício após reset; `build.cmd` e `test-resetguard.cmd` passaram. Apenas sonda usa as etapas; sem validação de concorrência ou hardware.
- **Fonte posterior não instalada:** rotina de parada usa o identificador de adaptador guardado no conjunto de recursos; build passou. Não há abertura WDI persistente.
- **Fonte posterior não instalada:** `NcmOpen` também rejeita enfileiramento quando a parada já foi solicitada; build passou. Isso não implementa fechamento WDI.
- **Fonte posterior não instalada:** status de etapas não executadas iniciam como `STATUS_DEVICE_NOT_READY`; criação de vdev exige WMI INIT e ECHO bem-sucedidos. Build passou; sem teste físico dessa mudança.
- **Fonte posterior não instalada:** a inicialização fail-closed também cobre status de snapshots, anéis CE/datapath, alocações e preparação RX; build passou. Ainda sem teste físico dessa ampliação.
- **Fonte posterior não instalada:** `NcmBootResourcesShutdown` usa orquestração testada com callbacks simulados: falha preserva proprietário, sucesso libera uma vez. Exige worker encerrado e exclusão de concorrência; API WDI e reset real não foram testados.
- **Fonte posterior não instalada:** shutdown rejeita `STATUS_PENDING` e outros status positivos não zero como conclusão; teste offline de retenção e build passaram.
- **Fonte posterior não instalada:** shutdown exige confirmação explícita de worker encerrado antes de tentar reset; testes com callbacks simulados e build passaram. A confirmação não substitui sincronização WDI.
- **Fonte posterior não instalada:** criação de proprietário MHI e liberação somente com posse do host expostas como APIs opacas; build e teste da guarda passaram. APIs ainda sem integração WDI ou teste direto.
- **Fonte posterior não instalada:** parada consulta sinal de remoção física e retém DMA se a remoção já foi notificada; leituras diagnósticas finais são evitadas quando possível. Build passou; corrida de remoção não foi testada.
- **Fonte posterior não instalada:** boot MHI e comando inicial agrupados em `NcmBootResourcesStart`, sem alterar a obrigação de reset após publicação. Build passou; ainda não há serviço persistente nem teste físico dessa extração.
- **Fonte posterior não instalada:** inicialização QMI agrupada em `NcmBootResourcesStartQmi`; build passou. O sucesso da troca QMI não indica prontidão WDI, e a extração não foi testada fisicamente.
- **Fonte posterior não instalada:** boot, comando MHI e troca QMI síncronos rejeitam status positivo não zero como conclusão; build passou. Não testado no hardware.
- **Fonte posterior não instalada:** worker salva callback/handle e limpa pendência antes de liberar rundown; a proteção agora é adquirida antes do enfileiramento. Vida do contexto e callback dependem do contrato WDI e não foram validados sob concorrência.
- **Novo na v0.100.8:** validação de autenticação/AID e limites do anel CE2, com rotina de reciclagem compartilhada pela sonda; não implementa abertura WDI persistente ou TX.
- **Investigação QMI:** tamanhos e tipos pedidos foram iguais em três sucessos upstream recentes e nas duas falhas da v0.100.9; o esquema de campos da resposta corresponde ao ath12k. Causa ainda desconhecida.
- **Investigação estática posterior:** os endereços numéricos do assert coincidem com retornos de chamadas no caminho de configuração de região `SCRATCH`; destino interno chamado não está disponível na imagem analisada. Causalidade e parâmetros dinâmicos permanecem não comprovados.
- **SCRATCH, continuação estática:** o caminho decodificado carrega `0x01473000` e `0x4000`, seleciona índice `0x1a` e alcança o wrapper `0x019e1964`; isso não é observação de registradores em execução nem identifica a causa do retorno.
- **Cobertura ELF:** na imagem upstream examinada, `0x01294108` e `0x01473000` não pertencem a nenhum intervalo virtual `PT_LOAD`; o wrapper `0x019e1964` possui bytes no arquivo. Isso não determina o conteúdo em execução.
- **Comparação de DMA:** nas dez evidências recentes consultadas, o indicador de igualdade físico/dispositivo de um common buffer foi 1 tanto em sucessos quanto em falhas; isso não verifica as demais alocações nem prova ausência de tradução.
- **Novo na v0.100.10:** verificação prévia de limites, alinhamento e sobreposição de regiões WLFW antes de responder QMI; teste offline e build passaram. Não comprova tradução DMA nem corrige o assert conhecido.
- **Novo na v0.100.12:** posse do boot DMA agrupada com os recursos da sonda; caminho normal testado fisicamente. O caso de falha de reset não foi exercitado.
- **Novo na v0.100.13:** registro M3 é retido com os recursos se o reset falhar; cancelamento é separado de remoção; comprimento CE2, posse de TX e guarda de reset têm testes offline. O caminho normal foi testado fisicamente, mas falhas de reset, fechamento WDI e TX continuam sem teste físico.
- **Posse DMA:** a sonda marca recursos antes do boot e os retém enquanto não houver reset confirmado. A guarda também exige operação e espera bem-sucedidas; não estabelece sozinha que o DMA parou.
- **Novo na v0.100.15:** contexto BHI e sua interface de I/O agrupados aos recursos alocados junto da janela MHI; build passou. A sonda ainda os fecha ao terminar.
- **Fonte posterior não instalada:** criação do conjunto de recursos e mapeamento MHI agrupados em construtor sem publicação DMA; `build.cmd` passou. Não implementa abertura WDI persistente.
- **Fonte posterior não instalada:** desmontagem dos recursos centralizada em rotina que conserva alocações se a posse DMA permanecer pendente. Build e teste offline da guarda passaram; rotina não exercitada no hardware.
- **Fonte posterior não instalada:** sonda enfileirada verifica parada após adquirir rundown e não inicia leitura de hardware se já estiver cancelada; build passou. Não cobre remoção que ocorra depois dessa verificação.
- **O que já está validado (hardware, v0.99.4 e v0.100.7):**
  - Identificação PCI/BAR0 e leitura de registradores BHI/MHI em hardware real.
  - Preparação nativa de `wlanfw20.mbn` via common buffers DMA e pulso de reset global do SoC.
  - Boot completo BHI/BHIe e conclusão das 28 trocas QMI.
  - Canais WMI/HTT ativos e datapath configurado.
  - Scan passivo real com detecção de redes e ciclo `vdev` (`start -> stop -> delete`) com reset limpo.
- **Novo em `v0.100.0` (offline):**
  - `wmiconn.c`: `WMI_PEER_CREATE` com vdev explícito, `WMI_VDEV_UP` (`0x5c`), `WMI_PEER_SET_PARAM`/`WMI_PEER_AUTHORIZE` (`0x64`) e correspondência de `WMI_PEER_ASSOC_CONF` (`0x6006`, tag `0x1b2`), conforme Linux v6.12.
  - `dot11assoc.c`: pedido de autenticação open system, RSN IE WPA2-PSK/CCMP, pedido de associação com SSID/rates/RSN e validação das respostas.
  - `build.cmd` compila e liga os dois módulos; todos os 16 testes offline passam.
- **Novo em `v0.100.1` (offline):** serialização WMI de associação de peer legada e de TX de gerenciamento, validação de conclusão, estado de posse DMA por descritor e parser limitado de candidato WDI. A resposta de associação verifica limites HTC/TLV. As capturas são apagadas antes da persistência; o coletor rejeita formato antigo. Os testes passaram; nenhum comando novo foi enviado ao hardware.
- **Próximo Passo Imediato:**
  - Atualizar a partir da v0.100.65 e observar a conclusão da pausa PnP durante a instalação.
  - Em rede própria de 2,4 GHz, validar o TX de gerenciamento, autenticação, associação WPA2-PSK/CCMP e entrada EAPOL na versão preparada.
  - Negociar capacidades para `WMI_PEER_ASSOC_COMPLETE` e `VDEV_UP`; implementar EAPOL e quadros TAL TX/RX, chaves PTK/GTK e autorização do peer.
  - Verificar DHCP e tráfego pela NCM865, além de falhas de boot WLFW, reset, remoção concorrente e wrap.
- **Estado físico atual:** a v0.100.65 carregou com Código 0 e listou três redes em três varreduras confirmadas por WDI e WMI. A varredura foi marcada no plano. O build local mais recente é v0.100.74.

---

# NCM865 no Windows 10: estado do port

Alvo: `PCI\VEN_17CB&DEV_1107&SUBSYS_E0F7105B`, Windows 10 x64 build 19045.
Pacote: `qcwlan64.sys` 3.1.0.1430, SHA-256
`e30bed58aa739f30c4bafb3ee091f6a768c9496ba9701b83a5cc18245898e439`.
Primeiro critério de aceitação: o adaptador deve indicar redes vistas pelo rádio
real em resposta a uma varredura WDI. A sonda própria capturou beacons reais,
mas ainda não os indicou ao Windows por WDI.

## Fronteira entre o driver e o Windows

Na [consulta pelo ID exato ao Microsoft Update Catalog](https://www.catalog.update.microsoft.com/Search.aspx?q=PCI%5CVEN_17CB%26DEV_1107%26SUBSYS_E0F7105B),
foram inspecionados os CABs [3.0.0.909](https://www.catalog.update.microsoft.com/ScopedViewInline.aspx?updateid=3815c0b1-7b1a-4a0b-acfd-474d0fcc6585)
e [3.1.0.1647](https://www.catalog.update.microsoft.com/ScopedViewInline.aspx?updateid=57c8b3d6-1f74-4218-90f2-8135b2f156f4).
Ambos têm catálogo com assinatura válida e reconhecem o subsistema E0F7105B,
mas a única seção de modelos de cada INF exige build 22000. O rótulo “21H2
and later” do catálogo não torna o segundo CAB aplicável ao Windows 10.
Essa verificação não cobre todos os pacotes intermediários ou OEM.

RVA (relativo à base PE `0x140000000`) | Observação no driver Qualcomm
--- | ---
`0x232575` | Chama o thunk de `WdfVersionBind` com o descritor KMDF 1.33 em `0x38e3a0`.
`0x23259a` | Chama a rotina de vínculo das extensões de classe. Um status negativo interrompe a inicialização antes da entrada do fabricante em `0x23ab4`.
`0x38e420`, `0x38e470` | Descritores NetAdapterCx 2.2 e WifiCx 1.2. As classes são vinculadas via WDF, não pela tabela de imports PE.

Os 133 imports por nome constam entre os exports dos cinco módulos correspondentes
na máquina Windows 10. A checagem não valida compatibilidade de ABI nem as
tabelas de funções fornecidas pelas extensões. Evidência REA da tabela PE:
`ev_51e357d36ff3d996b19836dbf4369efd52faeb6164162c5d0453b1a17ae5a872`.

## Arquivos da placa

Em `qcwlan64.inf`, a linha 45 seleciona `QcWlan_NCM865_M.ndi`. Essa seção
inclui `BD_NCM865.reg`, que configura `bdwlan_wcn785x_2p0_ncm865.elf` e
`EnableCustomizedRegdomain=4` (linhas 807–809). A variante `QC_revB` é
configurada por outra seção. A lista de cópia também inclui `regdb.bin`.

Inspeção dos cabeçalhos ELF little-endian dos arquivos desta versão:

| Arquivo | Bytes | Cabeçalhos de programa |
| --- | ---: | ---: |
| `wlanfw20.mbn` | 6082624 | 26 |
| `phy_ucode20.elf` | 299660 | 1 |
| `bdwlan_wcn785x_2p0_ncm865.elf` | 88780 | 1 |

Esses dados identificam os insumos. Não demonstram transferência PCIe,
inicialização do firmware ou aceitação de comandos de varredura.

## Validação restante

No [modelo WDI do Windows 10](https://learn.microsoft.com/windows-hardware/drivers/network/wdi-miniport-driver-design-guide),
`WdiWiFi` fornece o componente superior; o componente do fabricante implementa
o acesso ao dispositivo. Ainda é preciso demonstrar a abertura do adaptador,
o início do firmware e a tradução de um pedido de scan em indicações reais de
BSS. Conexão autenticada, tráfego bidirecional e retomada após suspensão são
critérios posteriores; compilar um `.sys` sozinho não comprova nenhum deles.

## Primeira unidade compilada: identificação PCI e BAR0

`build.cmd` compila `pci.c` com MSVC x64 e WDK 19041 em `build/pci.obj`.
`NcmLocateBar0` foi escrita para uma futura rotina de abertura do adaptador:
verifica a identidade PCI, decodifica BAR0 e procura o recurso de memória
traduzido correspondente. Não habilita DMA, não mapeia nem escreve registradores.
A decodificação foi exercitada em modo usuário com sete cabeçalhos PCI sintéticos
(BAR 32/64 bits, I/O, endereço zero, tipo reservado, outra placa, bridge).
A leitura por NDIS e o pareamento de recursos não foram exercitados no hardware.

## Inicialização observada no binário Qualcomm

O chamador em `0x20F179` espera um evento. Em `0x20F19B`, chama `MHIDownloadSBL`
(`0x20FB30`); se houver sucesso, espera a transição de estado em `0x20F1C0`.
Em `0x20F279`, chama `MHIDownloadFW` (`0x20F900`). As funções estão identificadas
por referências a strings de log e pelas instruções do chamador.

O primeiro estágio programa endereço e comprimento da imagem e consulta o estado
pela interface BHI. O segundo usa um vetor BHIe, cujo tamanho programado é
`contagem * 16`. A base usada nas operações de registrador é carregada de um
campo de contexto: não se demonstrou que ela coincida com o início de BAR0.
Não se deve usar o tamanho total de `wlanfw20.mbn` como comprimento de ambos os
estágios.

### Preparação dos dados para transferência

O trecho `0x20D17E–0x20D194` configura segmentos de 512 KiB, SBL de 256 KiB e
alinhamento de 16 KiB. `0x20F721–0x20F7A7` copia a imagem desde o byte zero e
grava entradas de dois inteiros de 64 bits: endereço DMA e comprimento. O SBL
usa o começo do primeiro segmento (`0x20F7CB–0x20F7E4`); ele não é removido da
imagem BHIe. `0x13F2C1–0x13F322` forma o sufixo `20.mbn` em um ramo de
seleção do firmware; a execução desse ramo na placa ainda não foi observada.

`firmware.c` implementa a preparação em buffers fornecidos pelo chamador.
`build.cmd` produz `build/firmware.obj`. Em teste em modo usuário, a função
reconstruiu os 6.082.624 bytes de `wlanfw20.mbn` sem diferenças a partir de
12 segmentos, com `0x4D040` bytes no último e `0xC0` bytes no vetor. Um último
segmento com capacidade insuficiente foi rejeitado antes de qualquer cópia.
Os endereços DMA do teste são sintéticos. O port ainda não cria mapeamentos
DMA nem efetua transferência ao dispositivo.

### Localização dos registradores de boot

Em `MHIInit`, o valor guardado em `ctx+0x20D8` (`0x20CD79`) é o mesmo
registrado como endereço BAR-0 (`0x20CDBE`). A chamada em `0x20D000` lê um
DWORD em `BAR0+0x28` (BHIOFF); `0x20D070–0x20D07F` soma esse valor à base e
armazena o resultado em `ctx+0x20E0`. A revisão é obtida separadamente de
`BAR0+0x224`: bits 15:8 para major e 7:0 para minor. Em `0x20CC15–0x20CC1A`,
a rotina consulta o ambiente de execução em `base BHI+0x28`.

`mhi.c` usa a base traduzida de `NcmLocateBar0` e solicita somente mapeamentos
de leitura para consultar esses três registradores. Requer que o chamador
garanta D0 e serialize remoção/parada. Não presume um valor fixo de BHIOFF.
O objeto compilado foi ligado a substitutos das rotinas de mapeamento para
sete testes em modo usuário: sucesso, duas falhas de mapeamento, registrador
indisponível, deslocamentos fora dos limites ou desalinhados e BAR curto.
Foram conferidos os limites, as liberações e a saída zerada em caso de falha.
Esses testes não observaram os valores reais dos registradores nesta placa.

### Binário de diagnóstico WDI

`build.cmd` gera `build/ncm865-diag.sys` a partir de `wdi/diagnostic.c`, `pci.c`
e `mhi.c`. `firmware.obj` é compilado separadamente: o diagnóstico não envia
firmware. A tabela de imports do `.sys` contém `NdisMRegisterWdiMiniportDriver`,
`NdisMDeregisterWdiMiniportDriver`, `NdisMGetBusData` e `MmMapIoSpaceEx`.
O `.sys` é x64, não está assinado nem foi carregado. Na abertura WDI, a tarefa
agenda a leitura e relata o resultado ao depurador; mesmo que a leitura seja
bem-sucedida, a conclusão da abertura retorna `NDIS_STATUS_NOT_SUPPORTED`.
Isso impede apresentar um rádio não inicializado como interface operacional.

`package.cmd` recompila o diagnóstico e gera o pacote em `build/package/`.
O INF declara apenas `PCI\VEN_17CB&DEV_1107&SUBSYS_E0F7105B&REV_01`,
confirmado entre os IDs PnP da máquina, com serviço sob demanda e arquivos
no Driver Store. O pacote foi submetido a `InfVerif /w` e `Inf2Cat` para
`10_VB_X64` (família do Windows 10 22H2); o catálogo foi gerado sem erros ou
avisos. O `.cat` não tem assinatura. Esses comandos verificam o pacote em
disco: não o adicionam ao Driver Store nem exercitam qualquer callback WDI.

### Resultado do teste físico (Windows 10 build 19045)

O pacote de teste em `build/probe-301b7ff3` foi instalado como `oem47.inf`
na instância `PCI\VEN_17CB&DEV_1107&SUBSYS_E0F7105B&REV_01\<INSTANCE_ID>`,
com Secure Boot desativado e assinatura de teste ativa. O certificado público
`<THUMBPRINT>` foi adicionado a `Root` e
`TrustedPublisher` da máquina.

Na abertura WDI, o diagnóstico gravou em `Device Parameters\Ncm865ProbeResult`
cinco DWORDs: `0`, `0x100`, `2`, `0`, `0` (status da leitura, BHIOFF, major,
minor e ambiente de execução). Isso confirma a leitura de BAR0 no dispositivo
real. A abertura terminou sem inicializar o rádio, por projeto; o PnP reportou
código 10 e o serviço ficou parado. Não ocorreu transferência de firmware.

### Preparação nativa do firmware e recuperação de falhas

Nas versões de teste `0.2.0.0` (`oem48.inf`) e `0.2.1.0` (`oem72.inf`),
o miniport abriu `wlanfw20.mbn` ao lado de seu `.sys` no Driver Store, verificou o
tamanho e o SHA-256 `784c07fc998133f114836173d7b4300fe1898e22ea347074c23387ec0b24fe27`
e preparou common buffers pelo adaptador DMA do PDO PCI. Em hardware, os quatro
DWORDs em `Ncm865FirmwarePreparation` foram `0`, `0x5CD040`, `0`, `0xC0`
(status da imagem, bytes, status DMA, bytes no vetor). Isso confirma a
preparação e a liberação pelo host; a placa não recebeu endereços nem doorbell.
Para criar o pacote assinado, `package.cmd test <thumbprint>` usa o certificado
de desenvolvimento e verifica o firmware contra o catálogo.

Na versão `0.2.1.0`, `IRP_MN_QUERY_INTERFACE` ao barramento devolveu sucesso
para `GUID_DEVICE_RESET_INTERFACE_STANDARD` e máscara de tipos `0x2`. O
barramento anuncia reset de **plataforma**, mas não o de **função**. Não foi
solicitado reset. Timeout não devolve a propriedade de common buffers depois
de uma doorbell. O loop de `MHIDownloadSBL` testa `BHI_STATUS[31:30] == 2` em
`0x20FD24`; o caminho de erro, por si só, não drena o dispositivo. O reset MHI
interno escreve o bit 1 em `BAR0+0x38` e espera o dispositivo limpá-lo;
o alcance desse reset sobre BHI antes da inicialização ainda requer evidência.

O reset global do SoC também foi identificado: `MHISetPCIESOCGlobalReset`
(`0x217F3C`) pulsa o bit 0 de `BAR0+0x3008`. A releitura em `0x218056`
verifica o acesso ao registrador, não o fim das leituras DMA já emitidas.
O [ath12k v6.12](https://github.com/torvalds/linux/blob/v6.12/drivers/net/wireless/ath/ath12k/pci.c#L219-L243)
usa o mesmo registrador com temporização diferente. Nenhum dos dois trechos
fornece um critério de liberação após timeout no ambiente PBL. A consulta ao
barramento e a preparação DMA acima foram físicas; esta investigação posterior
do reset foi estática. Não foi enviado firmware nem executado reset global.

### Teste físico do pulso de reset, sem DMA publicado

Na versão `0.2.2.0` (`oem73.inf`), uma solicitação de uso único foi consumida
antes do pulso. Após liberar os buffers ainda não publicados, o driver leu
`BAR0+0x3008`, escreveu o valor com o bit 0 ligado, aguardou 30 ms, escreveu o
valor com esse bit desligado e aguardou 10 ms. O registro do teste
`Ncm865SocResetResult` contém `0, 4, 4, 0, 0x100, 0x0200, 0`: status do
pulso, leituras anterior e final, status da sondagem posterior, BHIOFF,
revisão e ambiente de execução. O endpoint permaneceu acessível em PBL.
O ensaio não mediu drenagem de DMA nem transferência de firmware.

### Sequência de power-on reconstruída do binário (RE)

A análise estática de `qcwlan64.sys` recuperou a sequência exata que antecede o
download do SBL, ausente na primeira tentativa física:

1. `MHIStart` (`0x20E9E0`) chama `MHIPMControlDevice(ctx, 0)`, que chama
   `BHIInit` (`0x20F3E4`). `BHIInit` monta o vetor de 12 entradas em
   `ctx+0xC0` e **zera 7 DWORDs do bloco BHIe em `+0x184..+0x1A0`** antes de
   enfileirar `BHIFirmwareDownloadWorkItem`.
2. `MHIPMControlDevice(ctx, 5)` chama `MHIPMSlaveModePowerOn` (`0x20B23C`):
   `MHIClearAllRegs` (`0x216A60`) zera `BAR0+0x10, 0x58, 0x5C, 0x60, 0x64,
   0x68, 0x6C`; depois `MHIPCIESwReset` (`0x21788C`) executa
   `MHISetPCIESOCGlobalReset` (`0x217F3C`, pulso do bit 0 de `BAR0+0x3008`) e
   `MHISetPCIEMHICtrlReset` (`0x217E8C`), que **escreve o literal `2` em
   `BAR0+0x38`** e aguarda 10 ms.
3. `MHISetBaseState` (`0x20E570`) lê `BHI+0x28` (`EXEC_ENV`); o valor 0 (PBL)
   leva ao estado base BHI (6) e `ProcessBHITransition` (`0x218C54`) sinaliza o
   evento `ctx+0x2078` que libera o work item.
4. O work item (`0x20F0C0`) espera o evento, executa `MHIDownloadSBL`
   (`0x20FB30`), depois `MHIReadyStateTransition` (`0x20BB24`), que espera
   `BAR0+0x38` bit 1 zerado **e** `BAR0+0x48` bit 0 (READY) ligado antes de
   escrever o estado MHI 2 em `BAR0+0x38` (bits [15:8]), e então chama
   `MHIDownloadFW` (`0x20F900`).

`fcn.14020BD54(ctx, n)` escreve `BAR0+0x38` com o estado em bits [15:8]
(`n << 8`, preservando o resto) e liga o bit 1 (reset) quando `n == 0`. A
única chamada durante o boot é `fcn.14020BD54(ctx, 2)` dentro do work item;
as escritas de `BAR0+0x38 = 2` da fase de power-on são diretas.

### Janela única BHI/BHIe

Não existe base BHIe separada: `ctx+0x20E0` é `BAR0 + BHIOFF`, com `BHIOFF`
lido de `BAR0+0x28` (`0x100` neste hardware). Os registros BHIe de vetor
(`0x150` endereço baixo, `0x154` alto, `0x158` tamanho, `0x160` doorbell) e o
bloco apagado por `BHIInit` (`0x184..0x1A0`) são endereçados a partir dessa
mesma base. `BAR0+0x2c` contém a versão de hardware (`0x224`, revisão `0x0200`),
não um deslocamento de janela.

### Probe de boot 0.4.0.0

`win10/mhiboot.c` implementa o probe multi-tentativa acionado pela chave
`Ncm865BootProbeOnce` (resultado em `Ncm865BootProbeResult`, 149 DWORDs =
596 bytes: 24 de BAR0, 15 de BHI, 10 de BHIe, 5 tentativas de 18 palavras e
10 palavras finais). As tentativas são:

| Tentativa | Sequência |
| --- | --- |
| `SblAfterPowerOn` | clear de registradores + BHIe `0x184..0x1A0`, reset SoC, `BAR0+0x38 = 2`, SBL (15,5 s) |
| `SblAfterPowerOnRetry` | mesma sequência, SBL com 3 s de orçamento |
| `SblBaseline` | SBL sem reset, para medir o efeito do power-on |
| `BhieVectorTable` | vetor BHIe (`TXVECADDR` = tabela de requisições, `TXVECSIZE` = contagem x 16) |
| `BhieLastSegment` | variante que aponta o último segmento |

O download BHIe espelha `MHIDownloadFW` e o Linux `mhi_fw_load_bhie`: endereço
alto, endereço baixo, tamanho, doorbell com token de 30 bits preservando os
dois bits superiores e espera por `BHI_STATUS[31:30] == 2`.

### Elevação administrativa no ambiente de teste

O `consent.exe` do UAC **aparece** quando o driver precisa ser instalado
(`Start-Process -Verb RunAs`), mas o prompt é cancelado após ~2 minutos sem
aprovação, então a instalação via `pnputil` não pôde ser executada a partir do
shell. Rotas tentadas e seus resultados:

- `fodhelper.exe` e `eventvwr.exe` com `HKCU\Software\Classes`: o Windows 10
  atualizado ignora a substituição do protocolo e abre a ferramenta padrão.
- `CMSTPLUA` (`ICMLuaUtil`): o registro `HKCU\Software\Classes\CLSID\...`
  funciona (o servidor COM chega a ser launched), mas o moniker
  `Elevation:Administrator!new:{...}` devolve `CO_E_CLASSSTRING` e a chamada
  direta do vtable devolve `ERROR_INVALID_FUNCTION`.
- Windows Installer: o serviço do instalador executa a ação, porém o pacote
  per-machine falha com **erro 1925** (sem privilégios) e o MSI per-user roda a
  ação sem impersonação no contexto do usuário, não como SYSTEM.
- `schtasks`, `runas` com conta `Administrador` (desabilitada) e compartilh
  administrativo: sem credenciais.

Para deixar o pedido de elevação autoexplicativo, `win10/tools/` gera
`NCM865 Wi-Fi Driver Installer.exe` (assinado com o certificado de
desenvolvimento), que executa `run-boot-probe.ps1` com privilégios
administrativos: instala o pacote 0.4.0.0, arma `Ncm865BootProbeOnce`,
reinicia o dispositivo e grava o resultado em JSON.

### Boot físico: 0.6.0.0 e 0.7.0.0

O registrador de conclusão do firmware é `TXVECSTATUS` em `BHI+0x168`
(`BAR0+0x268`), com código nos bits [31:30] e token nos bits [29:0].
`BAR0+0x2c` fornece `BHIEOFF=0x224`, de modo que `BHIe+0x44` e `BHI+0x168`
são o mesmo registrador. Isso corrige a interpretação anterior de `0x224`
como versão de hardware. O status `BHI+0x2c` pertence ao download do SBL.

Na 0.6.0.0, 5 de 8 cenários concluíram BHIe; por exemplo, `TXVECSTATUS`
`0x9D827501` com token correspondente. Na 0.7.0.0 os dois boots chegaram
a `EXECENV=2` (AMSS) e `MHISTATUS=0x0101` (READY). Pedir M0 sem os
contextos/rings levou a `0xFF05` (SYS_ERR) e `EXECENV=3` (RDDM).

### Transição M0 confirmada: 0.8.0.0

`qcwlan64.sys` `MHIReadyStateTransition` (RVA `0x20BB24`) espera READY,
programa a MMIO (`0x2172D0`), prepara os rings de eventos
(`0x219CA8`, estágio 1) e então solicita M0. `MHIInitDevMem` (`0x20D2A0`)
confirma contextos de 44 bytes: 22 canais em `+0`, comando em `+0x3c8`
e 2 eventos em `+0x3f4`. A tabela em `0x38E0F0` define 16 TREs de
controle e 128 de dados; cada TRE tem 16 bytes.

Os registradores relativos ao BAR0 usados são `MHICFG` (`0x10`),
`CHDBOFF` (`0x18`), `ERDBOFF` (`0x20`), `MHICTRL/MHISTATUS`
(`0x38/0x48`), `CCABAP/ECABAP/CRCBAP` (`0x58/0x60/0x68`), `CRDB`
(`0x70`) e as bases/limites de controle (`0x80/0x88`) e dados
(`0x98/0xa0`). Para este teste a janela DMA cobre apenas a arena dos
rings, com endereços e limites verificados por leitura de retorno.

Em 08/12/2026, a versão 0.8.0.0 (`oem86.inf`) concluiu SBL e BHIe com
`TXVECSTATUS=0x8CCA17CB` e `SeqMatch=1`. `MHICFG=0x00020000`;
`MHICTRL=0x00000200`; `MHISTATUS: 0x0101 → 0x0201`; `EXECENV=2`
durante a transição. O reset posterior retornou a `EXECENV=0` e os
buffers foram liberados. O diagnóstico sob demanda usa apenas
`Ncm865BootProbeOnce` no registro. A interface permanece com Código 10.

Linux v6.12 já associa `17cb:1107` a WCN7850 em `ath12k/pci.c`.
`ath12k/mhi.c` usa os canais IPCR 20 (TX) e 21 (RX) com o ring de eventos
1 em AMSS. A tabela Qualcomm para NCM865 também contém 20 e 21. Isso
dá uma referência para o transporte QRTR/QMI; a compatibilidade dos
protocolos de firmware e da inicialização WMI ainda precisa de validação.
No binário Qualcomm, `ipcr_mhi_xport_open` (RVA `0x2E6770`) confirma o
transporte IPCR sobre MHI. As strings `wlfw_ind_register_send_sync_msg`,
`wlfw_respond_mem_req_send_sync_msg` e `wlfw_send_bdf_download_req` ligam
esse transporte à sequência QMI WLFW de registro de indicações, alocação
de memória de firmware e configuração da placa.

### Comando MHI confirmado: 0.9.0.0

Em 08/12/2026, `oem87.inf` voltou a atingir `MHISTATUS=0x0201` e executou
um NOP no ring de comandos. O ring de controle recebeu o evento de conclusão
`0x00210000`, com código `0x01` (`dword0=0x01000000`) e ponteiro para o
TRE exato submetido. O reset de encerramento devolveu `EXECENV=0` e liberou
os buffers. O miniport continua em modo diagnóstico.

### Abertura física dos canais IPCR: 0.10.0.0

Em 08/12/2026, `oem88.inf` atingiu M0 e os comandos `START_CHAN` para
20 (TX) e 21 (RX) retornaram sucesso (`0x01`). Após enfileirar 4 buffers
de RX e um HELLO QRTR, o probe expirou em M0 sem observar conclusões
de transferência ou um anúncio WLFW. O reset de encerramento liberou
os buffers.

### Transferência IPCR: 0.11.0.0

`oem89.inf` repetiu M0 e `START_CHAN` com sucesso. Os dois contextos
chegaram ao estado `RUNNING` (`2`), mas o ring de dados não recebeu
eventos. O dump de progresso relativo de RP resultou em offsets fora
dos rings; é preciso registrar os RPs brutos para distinguir um valor
escrito pelo dispositivo de um cálculo feito com a base incorreta.
O reset voltou a liberar os buffers.

O binário Qualcomm usa o limite padrão `0xffffffff` no alocador de TREs
(`PopulateTRERing`, RVA `0x21BFD4`) e escreve `1` no doorbell 127 em
`MHIAssertDeviceWake` (`0x20C300`). A 0.12.0.0 testa esses dois detalhes
e captura os RPs brutos imediatamente após `START_CHAN` e após a
tentativa de transferência.

### Bloqueio atual: RP inválido após START_CHAN (0.12.0.0 e 0.13.0.0)

- `oem90.inf` (0.12.0.0): a arena ficou abaixo de 4 GiB e o wake foi
  mantido durante o teste. Ambos os comandos de abertura retornaram
  sucesso, mas os RPs já eram `0x0000000100000001` (TX) e
  `0x0000000100000002` (RX) após `START_CHAN`. Não houve evento de dados.
- `oem91.inf` (0.13.0.0): os contextos passaram a ser preenchidos antes
  de publicar `CCABAP`. Os RPs antes dos comandos eram `0x99CA0000` e
  `0x99CA0400`, os endereços esperados. Os RPs após os comandos voltaram
  aos mesmos valores inválidos da 0.12.0.0, que coincidem com os pares
  `(chtype, erindex)`. O probe retornou `STATUS_DATA_ERROR` antes de
  enfileirar qualquer transferência e confirmou o reset e a liberação.
- Os dumps demonstram a alteração de RP na transição `START_CHAN`; ainda
  não demonstram o motivo. `qcwlan64.sys` `MHIInitChannelContext` (RVA
  `0x21AF20`) grava o endereço inicial nos offsets `0x0c`, `0x1c` e `0x24`,
  e `MHISendCommand` (RVA `0x21A3C4`) usa `0x12` para abrir o canal.
  A imagem `wlanfw20.mbn` é ELF32 ARM sem símbolos; contém strings de
  `mhi_core_process_command` para esse caminho, mas a análise estática
  inicial não resolveu a rotina que grava os contextos.
- O Windows ainda exibe Código 10 para o `oem91.inf`; `netsh wlan show
  interfaces` não enumera uma interface sem fio. O teste de internet
  pela própria NCM865 ainda não é possível.

### Análise do firmware e teste de doorbells: 0.14.0.0

O cabeçalho de `wlanfw20.mbn` anuncia ELF32 ARM, mas a entrada `0x017A7300`
e a região MHI em `0x014B9670` decodificam como Hexagon com LLVM 14 no
WSL Ubuntu. As referências a strings de log identificam a rotina
`mhi_core_process_command` em `0x014B9670`; `0x014B9720` distingue
`START_CHAN` (`0x12`), que chama `0x01229C04` em `0x014B97E8`.
O alvo da chamada fica fora dos segmentos do arquivo. Para canais
comuns, o caminho de flush (`0x014BA888`) usa stride de 44 bytes
(`0x014BA9A4`) e, no estado `RUNNING`, publica o estado e os dwords do
RP em `+0x1c/+0x20` (`0x014BA904`). Isso confirma o offset de destino
observado, mas não expõe o código que produz o valor de RP.

Em 08/12/2026, `oem92.inf` (0.14.0.0) publicou os doorbells de TX/RX
com ambos os rings vazios antes de `START_CHAN`. M0 e os dois comandos
continuaram a funcionar, mas os RPs voltaram a `0x0000000100000001`
e `0x0000000100000002`. A sonda abortou com `STATUS_DATA_ERROR` antes
de enfileirar dados e confirmou a liberação dos buffers.

### Isolamento do valor de RP: 0.15.0.0 e 0.16.0.0

`oem93.inf` (0.15.0.0) repetiu o teste com a janela DMA `0..0xffffffff`
usada pelo driver Qualcomm. Os endereços continuaram corretos antes de
`START_CHAN`; os RPs inválidos de TX e RX não mudaram.

`oem94.inf` (0.16.0.0) restaurou a janela restrita à arena, mudou apenas
o índice do ring de eventos do TX de 1 para 0 e preservou o RX em 1.
A metade alta do RP de TX mudou de `1` para `0`, e o RP de RX continuou
em `0x0000000100000002`. Os dois RPs reproduzem os dwords `chtype` e
`erindex` do contexto, em vez do endereço válido de início do ring.
A sonda abortou antes de publicar transferências.

### Comparação de imagens do Microsoft Update

As versões 3.1.0.1647 e 3.0.0.909 do Microsoft Update listam exatamente
`PCI\VEN_17CB&DEV_1107&SUBSYS_E0F7105B`. `signtool verify /pa /c`
validou cada firmware no seu catálogo original. `package.cmd` permite
selecionar a imagem como terceiro argumento; o instalador copia a mesma
imagem já assinada no catálogo do pacote de teste. `bootimage.c` exige
tamanho e SHA-256 conhecidos antes de liberar uma imagem para DMA.

`oem95.inf` (0.17.0.0) usou só o firmware da 3.1.0.1647
(`E67A2A3CFB1442C897E1BB96F482508880CCE5C7F5E982E97885C6F124FB2179`)
com o miniport Windows 10. O firmware completou o boot e M0, mas
repetiu a escrita de `chtype/erindex` nos RPs após `START_CHAN`.

`oem96.inf` (0.18.0.0) usou só o firmware da 3.0.0.909
(`597717F075A5259E53997CB8A94526A373DC8D99B1C8CEAD8A83824338A85F7A`).
Também completou SBL, BHIe e M0 (`MHISTATUS=0x0201`, `EXECENV=2`) e
recebeu sucesso de `START_CHAN` nos dois canais. O RP foi novamente
`0x0000000100000001` no TX e `0x0000000100000002` no RX. A sonda abortou
antes de transferir dados e confirmou a liberação dos buffers.

Resultado comum às três imagens: inicializar os doorbells antes dos
comandos ou variar a janela DMA não altera o problema. O índice de
eventos controla diretamente uma metade do RP inválido. A rotina
chamada em `0x01229C04` no caminho da 3.1.0.1430/3.1.0.1647 não está
nos segmentos distribuídos, e não há evidência para reformatar o
contexto ou substituir o ponteiro escrito pelo firmware. A versão
instalada 0.18.0.0 continua sendo uma sonda de diagnóstico (Código 10).

### Correção do RP e imagem upstream NCM865

`oem97.inf` (0.19.0.0) testou restaurar os RPs somente quando o canal
estava `RUNNING`, a base, o tamanho e o WP ainda descreviam o ring
original vazio e o RP continha exatamente `chtype/erindex`. A restauração
foi confirmada nos dois canais (`RestoredCursors=3`), mas os cursores não
avançaram após publicar os descritores de IPCR. Nenhum evento chegou e
o teste expirou em M0; o reset liberou os buffers.

`oem98.inf` (0.20.0.0) usou a imagem pública
`ath12k/WCN7850/hw2.0/ncm865/amss.bin`, blob Git
`9e34a975b45fe1d987d8c877816c2c31ef99a6b0` de `kernel-firmware/linux-firmware`,
SHA-256 `FFBCCCBDFB19402B734132544D30C4C6DD940E71FE6C530AC11E9C6F494B3477`.
O firmware autenticou e completou SBL, BHIe e M0. Na ordem original do
miniport (BHIe depois do SBL e antes do M0), `START_CHAN` devolveu novamente
RPs inválidos. A sonda interrompeu o teste antes de publicar transferências;
a tentativa de restaurar RPs não foi mantida nessa versão.

`oem99.inf` (0.21.0.0), com a mesma imagem upstream, usou a geometria
WCN7850 do `ath12k` (128 contextos de canal; anéis de eventos de 32 e
256 entradas) e publicou os contextos antes de BHIe. O hardware entrou
em M0 ainda com `EXECENV=1` (SBL), completou BHIe e manteve M0 em AMSS.
Os dois `START_CHAN` retornaram sucesso e os mesmos RPs inválidos.

`oem100.inf` (0.22.0.0) habilitou MSI pelo NDIS e recebeu seis
interrupções com uma mensagem alocada. O resultado de RP não mudou.
`oem101.inf` (0.23.0.0) deslocou `CCABAP` em 36 bytes para que cada
contexto IPCR coubesse numa linha de 64 bytes. A leitura de volta
confirmou a nova base; os RPs inválidos persistiram.

O trecho Hexagon `0x014BA9D0..0x014BAA08` explica a repetição dos
valores. O bitmap do estado `RUNNING` seleciona apenas os dwords nos
offsets `0`, `28` e `32` (estado e RP). O loop avança o offset de
destino em quatro bytes por iteração, mas o ponteiro de origem só
avança depois de uma cópia. Portanto o segundo e terceiro dwords
copiados vêm dos offsets `4` e `8` da origem (`chtype` e `erindex`).
Isso identifica a falha no writeback do RP compartilhado, sem
determinar se o cursor interno usado para transferências foi afetado.

`oem102.inf` (0.24.0.0) usou 512 KiB no BHI e aguardou as tarefas
AMSS antes dos comandos de canal. A transferência BHIe confirmou o
token e chegou a AMSS; os RPs continuaram reproduzindo os campos.
O teste simulado de BHI foi recompilado com `/W4 /WX` e retornou 0.

`oem103.inf` (0.25.0.0) manteve o RP de canal sob controle do firmware,
permitiu a assinatura conhecida da falha de writeback para rings
vazios e usou a conclusão de eventos para confirmar transferências.
O TX do HELLO completou (`TxEvents=1`); o RX recebeu HELLO e NEW_SERVER
(`RxFrames=2`). O serviço QRTR WLFW `0x45` anunciou instância `0x101`,
nó 7, porta 1. O RP do ring de eventos avançou normalmente até a
terceira entrada e nenhum evento dependeu da busca por slots ainda
não anunciados. O reset de encerramento liberou os buffers.

`oem104.inf` (0.26.0.0) enviou a solicitação QMI WLFW `PHY_CAP`
(`0x0057`) pelo canal recém-validado. A resposta correlacionada com a
transação, o nó e a porta devolveu resultado `0` e erro `0`. No total
houve duas conclusões de TX e três quadros RX; o RP do ring de eventos
avançou até a quinta entrada. Os buffers foram liberados após o reset.

`oem105.inf` (0.27.0.0) concluiu `PHY_CAP` e `IND_REGISTER`, mas
`HOST_CAP` devolveu resultado `1`, erro `1` (mensagem malformada).
O TLV `num_clients` (`0x10`) havia sido codificado em um byte;
o esquema QMI do `ath12k` especifica quatro bytes.

A 0.28.0.0 codifica `num_clients` como `u32` e inclui os campos de
plataforma e a máscara de recursos do WCN7850 usados pelo `ath12k`.
A confirmação esperada é `HOST_CAP` com resultado zero, seguida da
indicação `REQUEST_MEM`; o probe só registra os pedidos nesse estágio.
O pacote e o instalador foram compilados e assinados; a execução
elevada foi cancelada antes da instalação, então esse resultado físico
ainda não foi coletado.

Na execução aprovada seguinte, `oem45.inf` (0.28.0.0) confirmou
`HOST_CAP` (resultado/erro zero). `REQUEST_MEM` pediu tipo 1 (DDR,
`0x6f0000` bytes) e tipo 4 (CALDB, `0x810000` bytes), total de
`0xf00000` bytes. O reset liberou os buffers da sonda.

`oem46.inf` (0.29.0.0) reservou 15 MiB com `AllocateCommonBuffer` e
enviou `RESPOND_MEM`. O firmware entrou em `SYS_ERR`
(`MHISTATUS=0x0000FF05`, estado `0xFF`) antes de responder: `QmiSent=4`,
`QmiReceived=3`, `MemAllocStatus=0`, `MemReady=0`. A alocação estava
fora da janela DMA programada no MHI.

`oem106.inf` (0.30.0.0) repetiu o teste com os buffers dentro do common
buffer principal (arena `0x1e000` mais a região WLFW `0x20000..`), agora
dentro da janela DMA. O `SYS_ERR` (`0xFF05`) se repetiu com os mesmos
contadores. O dump registra a base do common buffer em `0x98B90000`, a
janela `CTRL/DATA` em `[0x98B90000, 0x99AAFFFF]` e os dois segmentos
WLFW em `+0x20000` (tipo 1) e `+0x710000` (tipo 4), ambos 64 KiB
alinhados e com o tamanho exato pedido.

A causa do `SYS_ERR` foi então procurada nas diferenças entre a sonda e
as duas implementações de referência, e duas divergências reais
apareceram:

1. **Janela de endere��os MHI.** `qcwlan64.sys` `MHIInitMMIO`
   (`0x1402172d0`) escreve `0` em `MHICTRLBASE` e `MHIDATABASE` e
   `0xffffffff` em `MHICTRLLIMIT` e `MHIDATALIMIT`. O `ath12k` do Linux
   faz o mesmo com `iova_start`/`iova_stop`, cobrindo todo o espaço de
   endereços de 32 bits do dispositivo. A sonda programava a janela em
   torno do common buffer, o que deixa qualquer memória fora dele
   inalcançável.

2. **Natureza da memória WLFW.** `qcwlan64.sys` importa
   `MmAllocateContiguousMemorySpecifyCache` e
   `MmFreeContiguousMemorySpecifyCache`. A função de resposta
   (`fcn.140143374`) aloca cada segmento pedido com
   `tamanho + 0x10000`, arredonda o endereço físico para cima na
   fronteira de 64 KiB e publica o endereço físico alinhado com o
   tamanho exato pedido. O `ath12k` usa `dma_alloc_coherent`, que é
   fisicamente contíguo para um dispositivo PCI. Um common buffer do
   NDIS só garante um endereço de dispositivo, que não precisa ser um
   endereço físico, e o firmware usa o próprio mecanismo de DMA para
   escrever nessas regiões.

A 0.31.0.0 implementa as duas correções: a janela MHI passa a
`[0, 0xffffffff]` e cada segmento WLFW passa a ser alocado com
`MmAllocateContiguousMemorySpecifyCache` (físico, contíguo, abaixo de
4 GiB, não cacheado), com o físico arredondado para cima em 64 KiB e o
tamanho exato publicado. A região WLFW saiu do common buffer, que agora
contém apenas a arena de contextos e anéis mais a área RDDM. O dump
passou a registrar `CommonPhysicalLow/High` e `CommonAddressMatch`
(compara o endereço físico do common buffer com o endereço de
dispositivo), os endereços publicados para o firmware
(`MemAddr0/1Low/High`) e os bytes crus do `REQUEST_MEM` recebido e do
`RESPOND_MEM` enviado, em `Ncm865QmiWireResult`. A evidência RDDM, com o
cabeçalho do dump de falha do firmware, passa a ficar em
`Ncm865RddmResult`.

### 0.31.0.0: o firmware ainda entra em SYS_ERR

`oem107.inf` (0.31.0.0) aplicou as duas correções acima. O `REQUEST_MEM`
pediu de novo tipo 1 (DDR, `0x6f0000`) e tipo 4 (CALDB, `0x810000`), e a
resposta foi montada byte a byte como o `ath12k` monta:

```
01 23 00 | 02 | desc0(17) | desc1(17)
```

onde cada descritor é `{ le64 endereço, le32 tamanho, le32 tipo, u8
restore }`. A janela MHI passou a `[0, 0xffffffff]`, o base de cada
segmento foi arredondado para cima em 64 KiB e o tamanho publicado é o
tamanho exato pedido.

O firmware aceitou a troca de memória (`QmiResult=0`, `QmiError=0`,
`MemReady=1`) mas depois entrou em `SYS_ERR` (`MHISTATUS=0x0000FF05`).
Nessa altura o RDDM foi capturado com sucesso pela primeira vez:
`Ncm865RddmResult` com `Status=0`, `Environment=3`,
`MhiStatus=0x0000FF05`, `RxStatus=0xBB41D80E`, `Token=0x3B41D80E`,
`BhiError=0x0006231D` e 8192 bytes de cabeçalho em
`rddm-header.bin`.

O assert foi decodificado a partir do dump:

```
cmnos_thread_patch.c:1174:0x8Asserted in:0x18ae920:0x1841d2c, line#2137
```

O índice 3 da tabela de exceções é `:MisAlgn`, acesso desalinhado no Q6.

### 0.32.0.0: o assert desaparece

A causa raiz foi encontrada comparando o `HOST_CAP` com o `ath12k` campo a
campo. O `ath12k` só envia os TLVs `m3_support` (`0x16`) e
`m3_cache_support` (`0x17`) quando `fw.m3_loader` é
`ath12k_m3_fw_loader_driver`, que é exatamente o caso do WCN7850 hw2.0. Sem
esses dois TLVs o firmware do Q6 entrava em `MisAlgn` ao tratar o
`REQUEST_MEM`.

A 0.32.0.0 acrescenta os dois TLVs e corrige o comparador
`CommonAddressMatch`, que comparava a base física do common buffer com o
endereço de dispositivo deslocado (`+0x8000`) e por isso acusava um
alarme falso. O comparador correto compara
`physical + (device - logical)` com `device`.

Resultado físico (`oem108.inf`, 0.32.0.0): o assert desapareceu.

```
IPCR Status        = 0x00000000 (SUCCESS)
QmiSent            = 5      QmiReceived = 5
QmiResult          = 0      QmiError    = 0
MemReady           = 1
MhiStatus          = 0x00000201 (M0, sem SYSERR)
TargetChipId       = 0x2    TargetSocId = 0x40170200
TargetBoardId      = 0xffffffff
CommonAddressMatch = 1
MemAllocStatus     = 0      MemPrepareStatus = 0
```

Nenhum RDDM foi capturado nessa execução
(`Ncm865RddmResult` com `0xC00000A3`, `STATUS_DEVICE_NOT_READY`): o
firmware não quebrou. Os quadros RX crus confirmam a sequência
`REQUEST_MEM` (0x35) → `RESPOND_MEM` (0x36, resultado 0) →
`FW_MEM_READY` (0x37) → `CAP` (0x24).

### 0.33.0.0: board data, regdb e M3

O handshake continua depois da troca de memória. A ordem vem do
`ath12k` (`ath12k_qmi_event_load_bdf`): `TARGET_CAP`, depois o regdb,
depois os dados da placa, e por fim o `M3_INFO`.

O layout dos TLVs foi conferido pelo limite do IDL do serviço WLANFW:
`QMI_WLANFW_BDF_DOWNLOAD_REQ_MSG_V01_MAX_LEN` vale 6182 bytes, que é
exatamente `4 + 7 + 7 + 7 + (3 + 2 + 6144) + 4 + 4` — isto é, os TLVs
`0x01` (valid), `0x10` (file_id, u32), `0x11` (total_size, u32),
`0x12` (seg_id, u32), `0x13` (dados, arranjo de bytes de comprimento
variável com prefixo u16), `0x14` (end) e `0x15` (bdf_type). Do mesmo
modo `QMI_WLANFW_M3_INFO_REQ_MSG_V01_MAX_MSG_LEN` vale 18, que é
`3 + 8 + 3 + 4`, o TLV `0x01` (endereço u64) mais o TLV `0x02`
(tamanho u32). A verificação está em
`qmi-layout-check.py`.

Os ficheiros são os do pacote OEM e são fixados por SHA-256:

| ficheiro | bytes | uso |
| --- | --- | --- |
| `regdb.bin` | 24278 | `bdf_type = 4` (regdb), 4 blocos |
| `bdwlan_wcn785x_2p0_ncm865.elf` | 88780 | `bdf_type = 1` (ELF), 15 blocos |
| `phy_ucode20.elf` | 299660 | conteúdo do `M3_INFO` |

O `qcwlan64.sys` confirma os nomes: as cadeias Unicode `%sphy_ucode20.elf`
e `%sphy_ucode.elf` e `%sregdb.bin` estão no binário, ao lado das
mensagens de log `wlfw_send_bdf_download_req`, `wlfw_m3_info_req_msg_v01`
e `wlfw_send_m3_download_req`.

Para transportar um bloco de 6144 bytes o pacote QRTR passa a ter 6221
bytes, o que não cabia na região de transmission antiga (6144 bytes no
total). A arena ganha uma zona própria de 2 x 8 KiB atrás dos buffers de
receção, e a região RDDM passa para `0x30000`. O M3 é copiado para uma
bloco fisicamente contíguo abaixo de 4 GiB, alinhado em 64 KiB, e
publicado pelo endereço e pelo tamanho exatos, como o `ath12k` faz com
`dma_alloc_coherent`.

#### Verificação do pedido de board data por engenharia reversa

O binário `qcwlan64.sys` foi decompilado com `radare2` + `r2ghidra`
para confirmar o layout exato dos pedidos. O resultado:

- `wlfw_send_bdf_download_req` (`fcn.140144508`) monta a estrutura
  `{u8 valid, u8 file_id_valid, u32 file_id, u8 total_size_valid,
  u32 total_size, u8 seg_id_valid, u32 seg_id, u8 data_valid,
  u32 data_len, u8 data[6144], u8 end_valid, u8 end, u8 bdf_type_valid,
  u8 bdf_type}` com 6180 bytes, e envia a mensagem `0x25`. O bloco é
  copiado para `+0x20` e o comprimento para `+0x1c`.
- `wlfw_m3_info_req_msg_v01` (`fcn.140144e08`) envia a mensagem `0x3c`
  com `{u64 endereço, u32 tamanho}` nos primeiros bytes, o mesmo que o
  `ath12k`.
- `fcn.140142720` escolhe `phy_ucode20.elf` quando a revisão do chip é
  2 e `phy_ucode.elf` nos restantes casos. O WCN7850 hw2.0 é a revisão
  2, portanto `phy_ucode20.elf` é mesmo o ficheiro M3.
- O chamador `fcn.140141918` envia o regdb, depois os dados da placa,
  depois (opcionalmente) a calibração e só então o `M3_INFO`, a mesma
  ordem do `ath12k`.

O wire dump real da 0.32.0.0 (`wire-8166f08990254e6596cd84d9e5dfaf2c.bin`)
também confirma o layout da resposta `CAP`: os TLVs observados foram
`0x02` (resultado), `0x10` (`chip_id = 2`, `chip_family = 4`, 8 bytes
planos, sem prefixo de comprimento), `0x12` (`soc_id = 0x40170200`),
`0x13` (versão), `0x14` (build), `0x15`, `0x17` e `0x1a`. **Não existe
TLV `0x11`**, ou seja, a resposta não traz informação de placa. O
`ath12k` nesse caso usa `ATH12K_BOARD_ID_DEFAULT` (`0xff`), que é o
`file_id` correto para o pedido de board data. A 0.33.0.0 foi corrigida
para usar `0xff` em vez de `0xffffffff`.

O `ath12k` configuraria o `buf_len` do canal IPCR em 8192 bytes
(`ath12k_mhi_config_wcn7850`), pelo que um pacote de 6221 bytes é
aceitável.

### 0.34.0.0: arranque da stack WLAN

Depois da indicação `FW_READY` (0x38) o firmware espera que o host ligue
a stack WLAN. A sequência vem de `ath12k_core_qmi_firmware_ready` →
`ath12k_qmi_firmware_start` (`ath12k_qmi_master.c:3685`) e tem três
pedidos:

| ordem | mensagem | conteúdo |
| --- | --- | --- |
| 1 | `WLAN_INI` (0x2f) | TLV `0x10` com um byte: `enable_fwlog = 1` |
| 2 | `WLAN_CFG` (0x23) | TLV `0x10` (`host_version`), `0x11` (`tgt_cfg`), `0x12` (`svc_cfg`) |
| 3 | `WLAN_MODE` (0x22) | TLV `0x01` (modo) e TLV `0x10` (`hw_debug`) |

O `WLAN_MODE` dá a confirmação mais forte do modelo de codificação:
`QMI_WLANFW_WLAN_MODE_REQ_MSG_V01_MAX_LEN` vale 11 e o pedido gerado
tem exactamente 11 bytes — `3 + 4` para o TLV `0x01` e `3 + 1` para o
TLV `0x10`. O `QMI_OPT_FLAG` do QMI não é codificado, pelo que o
`sinalizador` de validade não aparece no wire.

O `WLAN_CFG` tem 362 bytes e usa as tabelas do WCN7850. Elas são
idênticas na árvore `v6.12` (`ath12k_hw.c`) e na variante WiFi 7 do
`master` (`ath12k/wifi7/ce.c`), 9 pipes e 14 serviços em ambos os casos:

| pipe | direção | entradas | bytes | flags |
| --- | --- | --- | --- | --- |
| 0 | saída | 32 | 2048 | 0 |
| 1 | entrada | 32 | 2048 | 0 |
| 2 | entrada | 32 | 2048 | 0 |
| 3 | saída | 32 | 2048 | 0 |
| 4 | saída | 256 | 256 | 8 (sem interrupção) |
| 5 | entrada | 32 | 2048 | 0 |
| 6 | entrada/saída | 32 | 16384 | 0 |
| 7 | entrada/saída H2H | 0 | 0 | 8 |
| 8 | entrada/saída | 32 | 16384 | 0 |

Os arrays são prefixados com o seu comprimento num **byte**, porque o
IDL usa `elem_size = sizeof(u8)` para o `QMI_DATA_LEN`; o `QMI_DATA_LEN`
do bloco de board data usa `sizeof(u16)` e por isso leva dois bytes. A
verificação byte a byte está em `qmi-wlan-check.py`, que reproduz o
encoding do driver e compara-o com as tabelas do Linux.

Os shadow registers (`TLV 0x17`) **não** são enviados. O `ath12k` calcula
essa lista a partir dos anéis que o próprio host vai programar
(`ath12k_ce_get_shadow_config` chama `ath12k_hal_srng_shadow_config`), e o
lado do host dos copy engines ainda não existe neste driver. Enviar uma
lista vazia ou inventada seria pior do que não a enviar.

#### Confirmação pelo driver Qualcomm

O binário `qcwlan64.sys` foi decompilado de novo para confirmar a
sequência contra uma implementação que funciona em produção. As funções
encontradas pelos registos de log `wlfw_wlan_ini_send_sync_msg`,
`wlfw_wlan_cfg_send_sync_msg` e `wlfw_wlan_mode_send_sync_msg` são
`fcn.140145c1c`, `fcn.14013e8b0` e `fcn.140145d6c`:

- `wlfw_wlan_ini_send` monta uma estrutura de **2 bytes**
  (`{u8 enable_fwlog_valid, u8 enable_fwlog}`) e envia a mensagem
  **0x2f**. É exactamente o TLV `0x10` com um byte que o driver
  constrói.
- `wlfw_wlan_cfg_send` monta uma estrutura de 1132 bytes e envia a
  mensagem **0x23**. A cada pipe de copy engine copia **cinco u32**
  (`pipenum`, `pipedir`, `nentries`, `nbytes_max`, `flags`) e a cada
  serviço copia **três u32** (`service_id`, `pipe_dir`, `pipe_num`),
  com os limites 12 pipes e 24 serviços. A lista de shadow registers
  v3 é um array de u32 com limite de 60.
- `wlfw_wlan_mode_send` envia a mensagem **0x22**.
- A ordem é `WLAN_INI` → `WLAN_CFG` → `WLAN_MODE`, e o `WLAN_CFG` é
  ignorado quando o modo pedido é 3 (suspensão).

Os identificadores, a ordem e o layout dos arrays coincidem com o que a
0.34.0.0 envia. A única diferença é o modo: o driver Qualcomm usa o valor
que lhe é passado e trata o modo 4 com um tempo de espera curto, o que
aponta para o modo de teste de fábrica. O modo normal é o 0, que é o que
o `ath12k` envia.

A evidência passou a incluir um **traço por pedido**: cada resposta é
guardada com o passo do handshake a que pertence, o identificador da
mensagem, o resultado e o código de erro. Com uma única execução sabe-se
qual dos pedidos foi rejeitado, mesmo numa troca com 20 blocos de board
data. Os campos novos são `WlanStage`, `WlanIniResult/Error`,
`WlanCfgResult/Error/Bytes`, `WlanModeResult/Error/Value` e
`QmiTraceCount/Base`, e o `read-boot-probe.ps1` decodifica o traço.

### Teste físico da 0.34.0.0: o crédito de recepção esgotou-se

A 0.34.0.0 arrancou e instalou sem intervenção. O utilizador aprovou o
pedido de elevação (o `win10\uac-loop.ps1` repetiu o pedido e a tentativa
das 09:38 foi aprovada) e a sonda correu de seguida. A evidência ficou em
`ncm-boot-c8e43b07043741cfb24fea2cf96d9508.json`.

O traço por pedido (campo novo) mostra o ponto exacto da paragem:

| troca | passo | mensagem | resultado |
| --- | --- | --- | --- |
| 0 | 0 | `PHY_CAP` (0x57) | 0 |
| 1 | 1 | `IND_REGISTER` (0x20) | 0 |
| 2 | 2 | `HOST_CAP` (0x34) | 0 |
| 3 | 3 | `RESPOND_MEM` (0x36) | 0 |
| 4 | 4 | `CAP` (0x24) | 0 |
| 5 | 5 | `BDF_DOWNLOAD` (0x25) | 0 |
| 6 | 5 | `BDF_DOWNLOAD` (0x25) | 0 |
| 7 | 5 | `BDF_DOWNLOAD` (0x25) | 0 |

`QmiSent = 9` e `QmiReceived = 8`: o quarto segmento do regdb (o que
carrega `end = 1`) foi enviado e **nunca foi respondido**. A captura do
wire confirma-o — as últimas quatro tramas são a resposta `CAP` (txn 5) e
três respostas `BDF_DOWNLOAD` (txn 6, 7, 8); a nona, com txn 9, não
chegou.

A hipótese principal está na mesma evidência: `RxFrames = 0x0C`, ou seja **12 tramas
recebidas**, e o driver publica exactamente **12 buffers** de recepção
(`NcmMhiIpcrRxBuffers = 12`). O crédito acabou exactamente quando o
firmware precisava de entregar a quarta resposta. A sonda não repõe
crédito: cada buffer consumido fica inutilizado.

Isso não exclui outro problema no pedido ou no firmware. O segmento foi comparado
a byte contra o `ath12k`:

| campo | valor no wire | valor do Linux |
| --- | --- | --- |
| TLV `0x01` (valid) | 1 | 1 |
| TLV `0x10` (file_id) | `0xff` | `ATH12K_BOARD_ID_DEFAULT` |
| TLV `0x11` (total_size) | `0x16d6` (5846) | `remaining` |
| TLV `0x12` (seg_id) | 3 | 3 |
| TLV `0x13` (data) | `0x16d8` (u16) + 5846 bytes | `sizeof(u16)` + dados |
| TLV `0x14` (end) | 1 | 1 (último segmento) |
| TLV `0x15` (bdf_type) | 4 (regdb) | `ATH12K_QMI_BDF_TYPE_REGDB` = 4 |

O `total_size` é o que **resta** (não o total do ficheiro) — confirmado no
código do Linux (`ath12k_qmi.c:2552` e `ath12k_qmi_master.c:2559`), e o
`QMI_DATA_LEN` escreve o comprimento do segmento actual, também
confirmado em `qmi_encdec.c:341`.

#### Correcção a aplicar: repor os buffers consumidos

O `ath12k` usa o MHI do Linux, cujo núcleo repõe os buffers à medida que
são libertados (`mhi_chan_prepare_buf`). O nosso probe de uso único
publica os 12 buffers uma vez e nunca repõe. A correção é:

1. Ao consumir uma trama de recepção, re-publicar o mesmo buffer no fim
   do anel de recepção, actualizar o `wp` do contexto do canal e tocar
   a campainha. O anel continua com 64 lugares, como o Linux
   (`num_elements = 64` em `ath12k_mhi_channels_wcn7850`).
2. Corrigir o cálculo do índice do buffer. Hoje o índice do *slot* do
   anel é usado como índice do *buffer*
   (`index = (pointer - rxRing) / NcmMhiElementBytes`), o que só funciona
   porque os primeiros 12 slots correspondem aos 12 buffers. Com a
   reposição o índice tem de vir do próprio endereço do buffer.

Os buffers de recepção continuam a ser 12; o que muda é que voltam a estar
disponíveis. O total de tramas que a sequência completa consome é cerca
de 33 (8 da fase de arranque, 4 do regdb, 15 do ELF da placa, 1 do
`M3_INFO`, 1 do `FW_READY` e 3 da fase WLAN), pelo que 12 buffers com
reposição são suficientes.

#### Outros factos apurados nesta fase

- O `AMSS` em uso (`ncm865-linux-amss.bin`, SHA-256
  `FFBCCCBDFB19402B734132544D30C4C6DD940E71FE6C530AC11E9C6F494B3477`)
  corresponde à imagem upstream NCM865 identificada acima e difere do
  `wlanfw20.mbn` OEM. Essa diferença, por si só, não prova nem descarta
  compatibilidade dos ficheiros auxiliares.
- O `read-boot-probe.ps1` descodifica agora o traço por pedido. O
  `Convert-Wire` e o `Convert-Rddm` devolvem objectos e não tabelas de
  hash, pelo que a enumeração passou a usar `.PSObject.Properties`.
- A fase WLAN continua por verificar: `FwReady = 0`, `WlanStage = 0` e
  os três pedidos `WLAN_INI`, `WLAN_CFG` e `WLAN_MODE` nunca foram
  enviados.

### Retomada: sondas 0.35 a 0.42

- 0.35 (`ncm-boot-b3633c18c2d1429bafe81c2874a1feaf.json`) instalou
  e apresentou novamente 12 tramas RX, 9 pedidos e 8 respostas. A
  tentativa de reciclagem não demonstrou progresso; não se pode concluir
  que a falta de crédito seja a causa única.
- 0.36 (`ncm-boot-359e289e32c94bb6968a5e9d881531df.json`) publicou 40
  buffers RX sem reciclagem e ampliou a arena. O firmware entrou em
  SYSERR após `RESPOND_MEM`, antes de `MEM_READY`: 6 tramas RX, 4 pedidos
  e 3 respostas. O reset foi confirmado e os buffers foram libertados.
  RDDM: `rddm-5a4dd39aeb4c48aab5460d045c0076db.bin`, com
  `cmnos_thread_patch.c:1174` e `line#2137`. A causa ainda não foi
  identificada; não assumir que alterar a quantidade de buffers a causou.
- O resultado 0.36 não testa se 40 créditos resolvem a paragem no regdb:
  o firmware falhou antes de chegar a esse ponto. Investigar o RDDM e as
  diferenças de endereços, alinhamento e geometria DMA antes de repetir.
- A repetição da 0.36 (`ncm-boot-f0c1cfcf20f34238a10dba359c27f2d4.json`)
  confirmou o mesmo SYSERR após `RESPOND_MEM`, com endereços físicos
  diferentes. A 0.37 reduz os buffers RX de 40 para 24, conservando as
  posições de RDDM da 0.36, para distinguir essa variável de outras
  alterações da arena. Ainda é apenas uma hipótese diagnóstica.
- Os eventos MHI apontam para o descritor TRE, não diretamente para o
  buffer; a versão 0.36 valida o endereço do buffer a partir do TRE.
- 0.37 publicou 24 buffers e ainda parou após 12 frames, no quarto
  segmento do regdb (`ncm-boot-f9dbd725f2494d11a09a4dcc5da2eb62.json`).
  Isso mostrou que o esgotamento dos 12 buffers não explicava aquela
  paragem inicial.
- 0.38 não testou o regdb pretendido: o instalador copiou o ficheiro OEM
  apesar de o catálogo ter sido gerado com outro. O carregador recusou-o
  por tamanho. O instalador foi corrigido para copiar os mesmos ficheiros
  do pacote assinado.
- 0.39 usou o regdb PCI de 24310 bytes extraído do `board-2.bin` do
  espelho `CirrusLogic/linux-firmware`, SHA-256
  `ada3f31b2e57af3e7a9afd3eab7b26a8067a0132cbad3212e02bb3f1f218c459`;
  parou no mesmo ponto (`ncm-boot-092bed1593af4f76957c589d33c51477.json`).
  O regdb OEM permanece intacto.
- 0.40 guardou os cabeçalhos QRTR e revelou `confirm_rx=1` no frame 6
  (índice zero), sem resposta `RESUME_TX` do host. A 0.41 implementou
  esse controlo de fluxo; o handshake passou o regdb e chegou a 24 frames,
  onde os 24 buffers RX inicialmente publicados se esgotaram.
- 0.42 acrescentou reciclagem dos buffers RX a partir dos TREs
  concluídos. No teste físico
  `ncm-boot-d95c8a5bd25d49f0887194436cfd6bf9.json` foram recebidos
  33 frames e todos os 28 pedidos QMI tiveram resposta de sucesso.
  Houve 19 segmentos de dados (4 regdb, 15 placa), `M3_INFO` 0x3c,
  indicação `FW_READY`, `WLAN_INI` 0x2f, `WLAN_CFG` 0x23 e `WLAN_MODE`
  0x22; os resultados e erros foram zero. O reset do SoC foi confirmado
  e os buffers foram libertados.
- Isto valida somente o handshake de firmware da sonda. O miniport ainda
  encerra a abertura intencionalmente com Código 10; após o teste a placa
  é reiniciada. Não há conectividade: faltam CE/SRNG, HTC, WMI, datapath e
  integração WDI/NDIS.

#### Próxima fronteira: CE do host

Não confundir a tabela enviada ao firmware em `WLAN_CFG` com a geometria
dos anéis no host. Na referência Linux `ath12k/wifi7/ce.c`, WCN7850 usa:

| CE | finalidade | entradas de origem host | entradas de destino host |
| --- | --- | ---: | ---: |
| 0 | HTC controle, host → firmware | 16 | 0 |
| 1 | HTT, firmware → host | 0 | 512 |
| 2 | controle HTC e WMI, firmware → host | 0 | 64 |
| 3 | WMI, host → firmware | 32 | 0 |
| 4 | HTT, host → firmware | 2048 | 0 |

Para cada destino, a referência aloca também um anel de status com o
mesmo número de entradas. A configuração exata de MSI, janelas PCI,
endereços de registradores, descritores e shadow registers ainda precisa
ser implementada e validada para este dispositivo; os valores acima são
referência de software, não resultados medidos neste Windows. Qualquer
memória DMA só poderá ser liberada após a parada ou reset confirmado do
dispositivo. O próximo marco é receber uma mensagem HTC real por CE2,
sem afirmar conectividade ou executar associações antes de implementar
as demais camadas.

#### Sondas CE/HTC/WMI 0.43–0.54

- A 0.43 confirmou a janela PCI CE (`0x310c` selecionado para
  `0x40000037` e restaurado) e a 0.44 configurou o anel CE0 vazio,
  conferindo os registradores. Nenhum pacote foi enviado nessa etapa.
- A 0.45 e a 0.46 tentaram recepção no CE1 sem dados. A tabela de serviços
  realmente mapeia o controle HTC de entrada ao CE2, não ao CE1.
- A 0.47 recebeu no CE2 o HTC READY: endpoint 0, dois créditos, tamanho de
  crédito 2176 e cinco endpoints. A primeira tentativa falhou no assert
  intermitente de `RESPOND_MEM`; a repetição obteve a mensagem.
- A 0.51 conectou HTT: resposta de sucesso, endpoint 1, tamanho máximo
  2040. A 0.52 conectou WMI: resposta de sucesso, endpoint 2, tamanho
  máximo 2040. A alocação WLFW abaixo de `0x90000000` permitiu o boot
  nessas execuções, sem provar a causa do assert anterior.
- A 0.53 enviou HTC `SETUP_COMPLETE_EX` e recebeu evento WMI. A 0.54
  guardou quatro eventos completos:
  `SERVICE_AVAILABLE` (0x3, 72 bytes), `SERVICE_READY` (0x1, 356),
  `SERVICE_READY_EXT` (0x4009, 1588) e `SERVICE_READY_EXT2` (0x4022,
  1316). Evidência:
  `ncm-boot-068c59d69113471685880b02ea21a6f8.json` e o seu `WireFile`.
  O decodificador somente de leitura é `win10/tools/decode-wmi.py`.
- Esses resultados são transitórios: a sonda reinicia o hardware, não
  mantém uma interface NDIS funcional e não demonstra associação,
  autenticação, endereço IP ou tráfego. Antes de `WMI_INIT`, a referência
  Linux também configura recursos e anéis do datapath; não é seguro
  assumir que se pode omiti-los.

#### Sondas de datapath 0.55–0.58

- A 0.55 configurou e leu de volta um anel CE3 de origem vazio; a captura
  `ncm-boot-4e38ff2b87824e40af549e01efe140ba.json` também contém quatro
  eventos WMI. Isso não demonstra envio de comandos WMI pelo CE3.
- A 0.56 selecionou a janela `0x40000014` e leu dez bancos WBM/TCL/REO
  zerados, restaurando o seletor anterior. Leituras zeradas não provam,
  isoladamente, que todos os offsets ou campos estão corretos. Captura:
  `ncm-boot-4a978ed703c944fdae3b0de711092a03.json`.
- A 0.57 configurou e leu de volta um TCL1 vazio. A 0.58 repetiu esse
  teste e configurou um SW-to-WBM vazio, sem publicar descritores;
  captura `ncm-boot-0e5f1dbee29c470dabac4438aa56fdf4.json`.
  A captura informa reset confirmado e buffers liberados. Os anéis
  de teste usam regiões reservadas da arena MHI existente, não uma arena
  de datapath independente.
- `dpplan.c` é um inventário local preliminar; seus testes verificam
  valores esperados no próprio projeto, não validam o hardware nem toda
  a inicialização SRNG. Endereços e layouts devem ser confrontados com
  as tabelas e os registradores específicos do chip antes de uso.
- A 0.59 configurou um REO de comandos vazio de 16 entradas, 48 bytes
  cada; leitura de volta `0xc000`, `0xc`, `0xc2`. Captura
  `ncm-boot-8ab540ed5e424bd48c5e07fb92f0938f.json`.
- A 0.60 configurou também o WBM2SW0 vazio, com leitura de volta do
  campo ID/tamanho `0x8008` e misc `0xc0`. A captura
  `ncm-boot-123877a7d103477f98c35891c126185c.json` registra quatro
  eventos WMI, reset confirmado e liberação de buffers. Não foi publicado
  nenhum comando REO nem recebido quadro nesses anéis.
- Na referência Linux v6.12, `ath12k_dp_alloc` precede a partida HTC;
  depois de `SERVICE_READY`, a sequência inclui configuração de cookie
  conversion, anéis de destino REO e descritores RX, antes de
  `ath12k_wmi_cmd_init`. A configuração vazia destas sondas não
  implementa essa sequência nem torna seguro presumir que ela seja
  dispensável.
- A 0.61 enviou um WMI ECHO: CE3 avançou o tail para 4, mas não houve
  resposta em três segundos (`0xc00000b5`); reset foi confirmado.
  Captura `ncm-boot-cdb946b1326a49b7a4657f2c2f2ecdc4.json`. O descritor
  omitiu o endpoint no campo metadata, diferentemente de
  `ath12k_hal_ce_src_set_desc`; portanto o timeout não demonstra que o
  comando esteja indisponível antes de `WMI_INIT`. A 0.62 corrige esse
  campo, pendente de validação no hardware.
- Na 0.62, mesmo com o endpoint no metadata, o ECHO também terminou em
  timeout; captura `ncm-boot-519e5767c3f44a91940d560a14522fbc.json`.
  Nenhuma hipótese sobre a causa foi comprovada.
- A 0.63 alocou arena DMA separada e configurou nela o WBM2SW0 vazio;
  captura `ncm-boot-ed267af2ac884021bec73525447c6464.json`. A 0.64
  publicou 63 endereços de descritores de link na lista idle WBM e leu
  head `0x7e`, misc `0xc3`; captura
  `ncm-boot-03c771dbb41940c8a0d19f0c4ddc370c.json`. Ambas registraram
  reset e liberação. A leitura do head não comprova consumo nem tráfego.
- `wmiinit.c` serializa offline o formato WCN7850 single-pdev do Linux
  v6.12 apenas para zero pedidos de memória; ainda não é chamado nem
  enviado. Seus valores de recursos espelham a referência, não provam
  que o datapath Windows já os implemente.
- A 0.68 capturou o TLV QMI de memória de dispositivo: CMEM começa em
  `0x113000`, tamanho `0x5000`; os demais intervalos são zero.
  Captura `ncm-boot-fc9433f8a40142d183cda3b38c11cf54.json`.
- A 0.69 recusou alterar a tabela CMEM porque ao menos um bit de
  habilitação da conversão já estava ativo (`STATUS_DEVICE_BUSY`,
  `0x80000011`). Nenhuma entrada foi escrita pela sonda; a captura
  `ncm-boot-4eed27cbfad544ef81fe7cbeb5e23d5b.json` informa reset e
  liberação. Não se sabe ainda se esses bits refletem estado inicial
  válido ou uma leitura inesperada da janela.
- A 0.77 enviou `WMI_INIT`, mas não obteve eventos em cinco segundos;
  o CE3 consumiu o descritor e o reset foi confirmado. Captura
  `ncm-boot-b407e6f50a184045a36230c40e6e4b13.json`.
  Revisão posterior da enumeração completa do Linux v6.12 revelou que
  o comando dessa versão usava tags incorretas: aliases multilinha
  foram contados indevidamente pelo extrator anterior. As tags corretas
  são `INIT_CMD=0x4a`, `RESOURCE_CONFIG=0x4b` e `ECHO_CMD=0x95`.
  Portanto os timeouts anteriores de ECHO e INIT não estabelecem falha
  do transporte ou indisponibilidade dos comandos.
- A 0.78 recebeu `WMI_READY`, com status interno zero; captura
  `ncm-boot-65b443bee6ac4d8ba3081e786cc36c23.json`. A 0.79 também
  recebeu versão HTT 3.143; captura
  `ncm-boot-da7501f08a904503988b819279a0b09b.json`. Nenhuma dessas
  sondas mantém a placa ativa após o reset.
- Duas tentativas da 0.80 falharam em `RESPOND_MEM` antes da etapa HTT,
  ambas com segmento 0 em `0x82e70000`; várias execuções anteriores
  passaram com `0x83e80000` e ao menos uma passou com `0x82e60000`.
  A 0.81 usa um limite inferior diagnóstico para evitar repetir o primeiro
  endereço. Isso é uma correlação, não uma explicação nem uma restrição
  comprovada do hardware.
- A 0.81 confirmou o consumo do comando HTT de configuração RX pelo CE4,
  com head `0x200` e tail `0`; isso não comprova aceitação ou recepção.
  A 0.82 recebeu de volta o valor WMI ECHO `0x86501234`. Na 0.83,
  um relatório de crédito HTC foi interpretado sem erros.
- A 0.84 enviou criação e remoção de vdev de estação e recebeu
  `WMI_VDEV_DELETE_RESP` (`0x5006`) para vdev 0; evidência
  `ncm-boot-bcec0b0cd1f94997a72199b820c299e0.json`. A placa foi
  reiniciada ao final. Ainda não houve varredura nem dados de rede.
- A 0.88 concluiu uma varredura passiva limitada aos canais 2412, 2437
  e 2462 MHz, após validar as regras do domínio `00`; captura
  `ncm-boot-88d7309404dc4b12aaffb0c2f1016ef5.json`. O firmware
  informou início e conclusão com motivo zero, sem quadro de gerenciamento.
  A 0.90 repetiu a conclusão e contou um evento de gerenciamento WMI;
  `ncm-boot-0e565dce62af44f4b53ac09b69e42c42.json`. O conteúdo do
  quadro não foi preservado nessa versão, logo não identifica uma rede.
  Ambas as sondas reiniciaram o SoC e não demonstram associação nem IP.
- A 0.91 preservou dois beacons da mesma rede no canal 1 (2412 MHz),
  captura `ncm-boot-e5c84fe06b8f4bf8b327b4ad191820a1.json`. O parser
  independente `wmibeacon.c` foi testado contra ambos os eventos reais
  e extraiu RSSI de -63 e -65 dBm. Ele ainda não está integrado ao WDI;
  o miniport continua rejeitando abertura e solicitações de operação.
- `wdibss.c` serializa isoladamente uma entrada BSS WDI com BSSID, quadro,
  RSSI, qualidade fornecida pelo chamador e canal de 2,4 GHz. Os testes
  sintéticos passaram e ambos os beacons reais produziram entradas de 364
  bytes. A qualidade 50 usada nessa prova é apenas valor de teste, não uma
  medição. A serialização ainda não está ligada a uma indicação NDIS/WDI.
- `NcmWdiBuildBssFromWmi` agora valida o evento WMI e usa o deslocamento e
  comprimento reais do quadro retornados pelo parser, sem pressupor posição
  fixa nem incluir o padding TLV. `wmibeacon.c` e `wdibss.c` também compilam
  no build kernel. A ligação ao fluxo de indicações e a posse persistente de
  recursos do adaptador continuam por implementar.
- `NcmWdiBuildBssIndication` prepara o `WDI_MESSAGE_HEADER` de 16 bytes
  para uma indicação não solicitada em uma porta válida seguido da entrada
  BSS. Os testes cobrem porta reservada, capacidade insuficiente e cabeçalho.
  A função apenas constrói o buffer: não chama NDIS e não cria uma porta.
- `wdi/bssindication.c` agora oferece a chamada a `NdisMIndicateStatusEx`
  para esse buffer, com números de porta WDI e NDIS fornecidos separadamente
  pelo futuro chamador. A função compila no build kernel, mas não é chamada
  pelo miniport diagnóstico e ainda não foi validada com uma porta ativa.
  Sua chamada exige proteção de ciclo de vida e buffer não paginável próprio.
- A 0.96 varreu passivamente os canais 1–11 e recebeu beacon da rede
  `<SSID_DE_TESTE>`, canal 8 (2447 MHz), RSSI -38 dBm; captura
  `ncm-boot-08cdd37090db4ba690ff3746b6eeb781.json`. O elemento RSN
  anuncia CCMP e PSK. Isso não é associação.
- A 0.97 iniciou o vdev de estação em modo passivo no canal 8 e recebeu
  resposta de início com status zero; captura
  `ncm-boot-d7f06875d6a84dddac456899ada2b9ca.json`. Antes disso, a
  0.95 recebeu ECHO WMI depois de cinco segundos de atendimento CE2.
- As duas tentativas seguintes da 0.98 falharam no carregamento SBL com
  leitura BHI `0xffffffff`, antes de QMI e do teste de parada do vdev.
  Ambas usavam endereço SBL acima de 32 GiB. A 0.99 solicitou DMA de
  32 bits e alocou SBL em `0x99bb0000`, mas falhou da mesma forma
  (`ncm-boot-a7d1ba6077d24175b20a3081fa1a67f8.json`); endereço alto
  portanto não explica sozinho a falha. O reset retornou sucesso segundo
  a checagem existente, mas isso não prova que o dispositivo voltou a
  aceitar boot. A causa permanece desconhecida.

### Elevação: o pedido expira sem interacção

O pedido de UAC é apresentado no *secure desktop* e expira sozinho ao fim
de cerca de 122 segundos. As medições mostram que o `consent.exe` chega
a aparecer e a expirar, e não que o utilizador o recuse: a sessão é a
consola activa e a conta é de administrador com token filtrado. Escrever
`PromptOnSecureDesktop = 0` para o prompt aparecer no desktop normal
também exige elevação, por isso não é uma alternativa.

Enquanto isso o `win10\uac-loop.ps1` repete o pedido de elevação com o
instalador assinado, de modo que basta carregar em "Sim" quando estiver
perto do ecrã. O log das tentativas fica em
`%LOCALAPPDATA%\Temp\opencode\uac-loop.log`.

### v0.100.0: primitivas de conexão e quadros 802.11 (offline)

- `wmiconn.c` acrescenta `WMI_PEER_CREATE` com vdev explícito e tipo de peer,
  `WMI_VDEV_UP` (tag `0x5c`), `WMI_PEER_SET_PARAM` com
  `WMI_PEER_AUTHORIZE=3` (tag `0x64`) e o casamento do evento
  `WMI_PEER_ASSOC_CONF` (`0x6006`, tag `0x1b2`). Layouts e identificadores
  foram confrontados com o Linux v6.12 (`drivers/net/wireless/ath/ath12k/wmi.h`).
- `dot11assoc.c` serializa o pedido de autenticação open system, o RSN IE
  WPA2-PSK/CCMP (`30 14 ...`), o pedido de associação com SSID, rates
  suportados, rates estendidos e RSN, e valida respostas de autenticação e
  associação. Os testes sintéticos cobrem tamanhos, endereços, IE e códigos de
  status.
- `build.cmd` passou a compilar e ligar `wmiconn.obj` e `dot11assoc.obj`;
  `test-wmiconn.cmd` e `test-dot11assoc.cmd` foram adicionados. As 16
  verificações offline passaram. Nenhuma delas toca o hardware.
- Esta versão não foi instalada: o pacote continua a exigir elevação e o
  miniport diagnóstico ainda encerra a abertura com `NDIS_STATUS_NOT_SUPPORTED`.
  Não há, portanto, conexão, associação ou tráfego reais a reportar.
- As credenciais da rede alvo não foram escritas em nenhum ficheiro deste
  repositório; a PSK também não é necessária ao driver, porque o handshake de
  quatro vias é conduzido pelo host WDI.

### v0.100.1 — associação legada e TX de gerenciamento (offline)

- `peerassoc.c` monta o comando de associação de peer com taxas legadas;
  `wmimgmt.c` monta o comando TX e valida a resposta de conclusão.
  `wmiconn.c` rejeita respostas de associação com comprimentos HTC/TLV inválidos.
- `mgmttxstate.c` mantém a posse de descritores publicados até conclusão
  correspondente ou reset confirmado; o teste exercita falha de reset,
  conclusão duplicada e esgotamento de IDs. Ainda não está ligado ao hardware.
- `wdiconnect.c` analisa um candidato BSS fornecido pelo host, sem persistir
  identificadores. A seleção exige ainda validação das demais restrições WDI;
  o parser não está ligado ao despachante OID.
- O driver apaga os arrays de evidência e RDDM antes de gravar o resultado;
  o coletor rejeita evidência sem marcador de privacidade e não grava saída
  textual do instalador ou mensagens do log de eventos.

### v0.100.2 — faixa de reserva WLFW (teste físico pendente)

- Após uma falha em `RESPOND_MEM` na 0.100.1, a reserva contígua tenta primeiro
  uma faixa observada em uma execução bem-sucedida, com fallback para o restante
  da faixa de 32 bits. A causa da falha não está comprovada.
- Compilação e assinatura passaram; testes de privacidade e posse DMA passaram.
  O teste físico falhou novamente após três respostas QMI; reset e liberação
  foram confirmados e o marcador de privacidade foi observado.
- A inspeção estática do segmento de firmware nos endereços do assert produz
  instruções Hexagon coerentes com SLEIGH, embora o invólucro ELF anuncie ARM.
  Esses endereços, isoladamente, não estabelecem a causa da falha de memória.

### v0.100.3 — evidência numérica de assert

- Extrai apenas função, chamador e linha de asserts antes de apagar os bytes
  brutos RDDM; nenhum texto ou identificador de rede é persistido.
- Testes offline de extração e privacidade passaram; pacote compilado e assinado.
  A sonda confirmou o mesmo assert numérico anteriormente observado; reset e
  liberação foram confirmados, e o marcador de privacidade foi preservado.

### v0.100.4 — validação limitada de parâmetros WDI (offline)

- O parser confronta o candidato com os parâmetros essenciais de uma conexão
  inicial WPA2-PSK/CCMP e rejeita opções não implementadas. Não autoriza TX;
  as demais validações e a integração OID continuam pendentes.
- Testes de parser, RSN e privacidade passaram; pacote compilado e assinado.

### v0.100.5 — comparação controlada do firmware

- Empacota a imagem OEM do pacote original, cujo SHA-256 confere com a lista
  de imagens aceitas pelo driver, mantendo a sequência MHI e o regdb da sonda.
- Compilação e assinatura passaram. No hardware, esta imagem completou 28
  trocas QMI com a mesma geometria da falha upstream, mas entrou em `SYS_ERR`
  após `WMI_INIT`; não houve varredura. Reset e liberação foram confirmados.
  Isso não comprova compatibilidade de associação ou dados.

### v0.100.6 — segunda imagem OEM

- Empacota a outra imagem OEM previamente verificada e aceita pelo driver,
  mantendo a mesma sonda e as mesmas salvaguardas de privacidade e reset.
- Compilação, assinatura e verificação do hash passaram. A sonda completou
  28 trocas QMI, mas entrou em `SYS_ERR` antes de `WMI_READY`; reset e
  liberação foram confirmados. Não houve varredura ou conexão.

### v0.100.7 — comparação da reserva conhecida

- Retorna à imagem upstream e tenta primeiro reservar a faixa exata usada na
  última execução completa, com fallbacks se não estiver disponível. O endereço
  é apenas uma variável diagnóstica; a causa do assert continua desconhecida.
- Pacote compilado e assinado; testes locais de privacidade e extração passaram.
- Testes de ambos os módulos e de autenticação/associação passaram.

**Resultado físico v0.100.7:** 28 trocas QMI, WMI READY e varredura
concluída, sem assert extraído; marcador de privacidade, reset e liberação
confirmados. A reserva usou a faixa observada na v0.99.4; uma execução não
estabelece a causa da falha intermitente. Associação e tráfego não foram testados.

**Repetição v0.100.7:** a segunda sonda também concluiu 28 trocas QMI,
WMI READY e scan usando a mesma faixa; sem assert extraído, com marcador de
privacidade, reset e liberação confirmados. Não houve associação nem tráfego.

**Fonte após v0.100.7:** resposta de autenticação exige sequência 2 e
associação bem-sucedida exige AID entre 1 e 2007. Testes offline de quadros e
parser WDI passaram, assim como `build.cmd`; fonte não empacotado nem instalado.

**Fonte após v0.100.7 — anel CE2:** o controle rejeita head além dos 30
descritores publicados e inconsistência entre produtor e consumidor; erro não
autoriza liberar DMA. Teste offline com wraparound e limites e `build.cmd`
passaram; fonte não empacotado nem testado no hardware.

**v0.100.8 — reciclagem CE2 compartilhada:** scan e serviço limitado usam a
mesma rotina de devolução dos buffers, preservando a ordem de barreiras e
doorbells; isso não implementa abertura persistente. Testes offline de CE2 e
privacidade passaram; pacote compilado e assinado sem erros ou avisos, teste
físico pendente.

**Resultado físico v0.100.8:** 28 trocas QMI, WMI READY, scan e serviço CE2
limitado concluídos; marcador de privacidade, reset e liberação confirmados.
Não houve associação nem tráfego.

**v0.100.9 — serviço CE2 prolongado:** sonda mantém o anel ativo por
30 segundos antes do ECHO e limita o ciclo a 40 segundos, ainda com reset
obrigatório. Pacote compilado e assinado sem erros ou avisos; teste físico
pendente. Não implementa abertura WDI persistente.

**Resultado físico v0.100.9:** a reserva usou o fallback em vez da faixa
preferida; QMI falhou em `RESPOND_MEM` com o assert numérico já observado.
O serviço de 30 segundos não foi alcançado. Marcador de privacidade, reset
e liberação foram confirmados; causa não estabelecida.

**Repetição física v0.100.9:** mesmo assert e falha em `RESPOND_MEM` em
outra faixa alternativa; reset, liberação e privacidade confirmados. O teste
prolongado não foi alcançado.

**Comparação offline após v0.100.9:** os registros redigidos de três sucessos
upstream recentes e das duas falhas mostram os mesmos tamanhos e tipos para
ambos os segmentos. O serializador usa os mesmos campos e larguras do esquema
ath12k (`u64`, `u32`, `u32`, `u8`). Isso não verifica o conteúdo em trânsito,
o mapeamento DMA ou a causa do assert; imagens OEM pedem tamanho diferente e
não constituem comparação controlada com o upstream.

**Fonte após v0.100.9 — validação WLFW:** antes de serializar a resposta,
confere que os segmentos pertencem às alocações, são alinhados, não se
sobrepõem e terminam até 4 GiB. Teste offline inclui limites e overflow;
`build.cmd` passou. Não instalado nem testado em hardware; erro não autoriza
liberar DMA sem reset confirmado.

**v0.100.10:** pacote com validação WLFW compilado e assinado sem erros ou
avisos; teste de limites passou.

**Resultado físico v0.100.10:** 28 trocas QMI, scan concluído e serviço CE2
por 30.176 ms; ECHO e ciclo de vdev confirmados, sem assert extraído. Reset,
liberação e marcador de privacidade confirmados. Não houve abertura WDI
persistente, associação ou tráfego.

**Fonte após v0.100.10:** contexto do adaptador preserva o callback de
conclusão de fechamento fornecido pelo WDI; compilação passou. Ainda não o
invoca, não mantém o dispositivo aberto e não altera a posse DMA.

**Fonte posterior — leitura CE2:** scan e serviço limitado compartilham a
validação de uma conclusão antes da reciclagem do buffer. Testes de estado
do anel e privacidade passaram, assim como `build.cmd`. A alteração não foi
instalada nem testada no hardware e não implementa serviço persistente.

**v0.100.11:** pacote com leitura CE2 compartilhada compilado e assinado sem
erros ou avisos; teste físico pendente. Mantém a sonda e o reset obrigatório.

**Resultado físico v0.100.11:** 28 trocas QMI, scan, serviço CE2 por
30.177 ms e ECHO concluídos; sem assert extraído, com marcador de privacidade,
reset e liberação confirmados. Não houve associação nem tráfego.

**Fonte após v0.100.11 — posse de boot DMA:** o ponteiro da alocação de
boot passou ao conjunto de recursos da sonda; se o reset falhar o conjunto
e a alocação continuam retidos. `build.cmd` passou; mudança não instalada,
sem teste físico de falha de reset e sem abertura persistente.

**v0.100.12:** pacote com boot DMA no conjunto de recursos compilado e
assinado sem erros ou avisos; teste físico pendente. Falha de reset não foi
simulada e o driver continua diagnóstico.

**Resultado físico v0.100.12:** 28 trocas QMI, scan e serviço CE2 por
30.166 ms, com ECHO, privacidade, reset e liberação confirmados. Não houve
associação ou tráfego; a retenção em falha de reset não foi exercitada.

**Fonte após v0.100.12:** o registro QMI da alocação M3 é retido com o conjunto
de recursos quando o reset não é confirmado; com reset seguro, o fluxo normal
continua liberando-o. `build.cmd` passou; alteração não instalada e falha de
reset não testada. Abertura WDI persistente continua pendente.

**Fonte posterior — cancelamento:** o indicador de parada da sonda foi
separado do estado de remoção física para permitir futuro fechamento WDI;
remoção inesperada sinaliza ambos. `build.cmd` passou; alteração não foi
instalada e ainda não implementa fechamento nem serviço persistente.

**Fonte posterior — comprimentos CE2:** a leitura de conclusão usa validação
compartilhada de comprimentos entre 8 e 2048 bytes. Testes offline cobriram
limites, rejeições e ponteiro nulo; `build.cmd` passou após ajuste de tipos
WDK. Mudança não instalada nem testada no hardware.

**Fonte posterior — posse TX:** `NcmMgmtTxReset` só aceita confirmação explícita
`1`, rejeitando erros negativos e outros valores sem liberar slots publicados.
Teste offline de posse e `build.cmd` passaram; TX não integrado ao dispositivo,
sem teste de falha de reset em hardware.

**Fonte posterior — guarda de reset:** extraída a verificação já existente de
ambiente de execução e registradores antes de liberar buffers. Testes offline
rejeitam M0, ambiente não zerado e leituras inválidas; `build.cmd` passou.
Esse predicado isolado não prova parada do DMA: o reset e a espera também
precisam ter sucesso. Não instalado nem testado em hardware.

**Fonte posterior — estado de posse DMA:** antes do boot o conjunto de
recursos é marcado como publicado; a limpeza retém o conjunto se não houver
reset confirmado. Testes offline cobrem ausência/falha de confirmação e
confirmação explícita; `build.cmd` passou. Não instalado nem exercitado em
falha física de reset; não implementa abertura ou fechamento WDI.

**v0.100.13:** pacote com verificação e estado explícito de posse DMA
compilado e assinado sem erros ou avisos; teste físico pendente. Continua
diagnóstico, sem abertura WDI persistente.

**Resultado físico v0.100.13:** QMI, scan, CE2 por 30.176 ms e ECHO
concluídos; privacidade, reset e liberação confirmados. Caminho de falha de
reset não foi exercitado; associação e tráfego continuam pendentes.

**v0.100.14 — recursos MHI:** a janela MHI fica no conjunto de recursos
alocado em vez da pilha; a sonda ainda fecha a janela e faz reset ao terminar.
Pacote compilado e assinado sem erros ou avisos; teste físico pendente.
Não há abertura WDI persistente.

**Resultado físico v0.100.14:** QMI, scan e CE2 por 30.181 ms concluídos,
com ECHO, marcador de privacidade, reset e liberação confirmados. O caminho
de falha de reset, associação e tráfego não foram exercitados.

**Fonte após v0.100.14 — contexto BHI:** contexto do dispositivo e interface
de I/O saíram da pilha e passaram ao conjunto de recursos da sonda, com a
mesma ordem de fechamento. `build.cmd` passou; não instalado nem testado no
hardware. Não implementa abertura ou fechamento WDI persistente.

**v0.100.15:** pacote com contexto BHI agrupado compilado e assinado sem
erros ou avisos; teste físico pendente. Ainda é uma sonda diagnóstica.

**Resultado físico v0.100.15:** `RESPOND_MEM` falhou com o mesmo assert
numérico anteriormente observado, em faixa alternativa; reset, liberação e
marcador de privacidade confirmados. Não houve scan, associação ou tráfego.
O resultado não estabelece que a reorganização BHI causou a falha.

**Fonte após v0.100.15 — criação de recursos:** a alocação do conjunto e o
mapeamento da janela MHI são uma operação com limpeza em falha, anterior à
publicação DMA. `build.cmd` passou; fonte não instalado nem testado no
hardware. A sonda continua fazendo reset e não abre o adaptador para tráfego.

**Comparação DMA após v0.100.15:** dez evidências redigidas recentes mostram
igualdade do endereço físico e de dispositivo para o common buffer medido,
tanto nas execuções bem-sucedidas quanto nas falhas. Na última falha, o common
buffer medido ocupava parte da faixa preferida para reserva WLFW; isso mostra
que as duas alocações não poderiam coexistir nessa faixa, mas não estabelece
qual ocupação impediu a reserva anterior nem por que o firmware falha em
outras faixas. A verificação não
cobre todos os buffers ou traduções.

**Fonte posterior — desmontagem de recursos:** a limpeza da sonda foi
centralizada após o término do worker; se houver posse DMA não revogada,
alocações potencialmente pertencentes ao dispositivo são retidas. O teste
offline da guarda e `build.cmd` passaram; a rotina de desmontagem e falha de
reset não foram testadas no hardware. Não há fechamento WDI persistente.

**v0.100.16:** criação e desmontagem dos recursos agrupadas; pacote compilado
e assinado sem erros ou avisos, teste físico pendente. O teste offline cobre
a guarda de posse, não a desmontagem integral nem uma falha real de reset.

**Resultado físico v0.100.16:** falha em `RESPOND_MEM` com o assert numérico
já observado, antes do scan; reset, liberação e marcador de privacidade
confirmados. O caminho de retenção por falha de reset não foi exercitado.

**Fonte após v0.100.16 — cancelamento antes da sonda:** worker verifica o
pedido de parada após adquirir rundown e pula acessos de hardware se ele já
estiver sinalizado; `build.cmd` passou. Não instalado nem testado sob corrida
de remoção e não implementa abertura ou fechamento WDI.

**Fonte após v0.100.16 — identificação TX:** o serializador e a verificação
de conclusão rejeitam descriptor zero, reservado pelo controle de posse DMA.
Testes de serialização e posse e `build.cmd` passaram; fonte não instalado,
nenhum quadro transmitido e abertura WDI ainda pendente.

**Investigação estática após v0.100.16:** com SLEIGH Hexagon, o endereço
`0x01841d2c` coincide com o retorno da chamada em `0x01841d1c` para
`0x018ae280`. O código anterior carrega seletor `0x1a`; esse ramo configura
uma região rotulada `SCRATCH` e chega à verificação de retorno em
`0x018ae8d8`. A linha numérica `0x859` é carregada antes da chamada de erro
em `0x018ae918`, cujo retorno é `0x018ae920`. Isso é mais consistente com
endereços de retorno do que com a interpretação anterior de inicialização
de plataforma. O destino interno `0x01294108` não foi decodificado na imagem;
os argumentos em execução e a razão do retorno não foram comprovados.

**Investigação estática SCRATCH, continuação:** a sequência decodificada em
`0x01841cdc–0x01841d28` carrega o seletor `0x1a`, `R2=0x01473000`,
`R3=0` e `R4=0x4000` antes da chamada. No ramo correspondente, o teste da
máscara permite chegar ao wrapper `0x019e1964`, que chama `0x01294108`.
Esses são valores inferidos de código estático; não são a captura de
registradores do dispositivo, não demonstram o mapeamento efetivo e não
provam relação causal com os endereços DMA do host.

**Cobertura estática SCRATCH:** inspeção dos program headers da imagem
upstream encontrou `0x019e1964` em um `PT_LOAD` com bytes no arquivo, mas
nenhum intervalo virtual `PT_LOAD` contém `0x01294108` ou `0x01473000`.
Isso delimita a cobertura dessa imagem, sem concluir que as regiões estejam
ausentes em execução ou atribuir a falha a ROM, RAM ou DMA.

**Fonte após v0.100.13 — serialização de sonda:** `NcmOpen` limita o trabalho
diagnóstico pendente a um por adaptador e rejeita abertura após remoção.
`build.cmd` passou; não instalado, sem teste de concorrência no hardware.
O callback de abertura ainda informa falha e não há serviço persistente.

**Fonte posterior — parada de recursos:** `NcmBootResourcesStop` reúne pulso
de reset, espera, leituras e confirmação de posse; não libera DMA e só revoga
a posse após todas as verificações. `build.cmd` e teste offline da guarda
passaram. A rotina não foi instalada nem testada fisicamente e não está
ligada ao fechamento WDI.

**v0.100.17:** pacote com rotina de parada agrupada compilado e assinado sem
erros ou avisos. Teste físico pendente; não há abertura WDI persistente.

**Resultado físico v0.100.17:** 28 trocas QMI, scan e CE2 por 30.181 ms,
com ECHO, reset, liberação e marcador de privacidade confirmados. Não houve
abertura WDI persistente, associação ou tráfego.

**Fonte após v0.100.17:** a rotina de parada usa o identificador guardado no
conjunto de recursos, em vez de recebê-lo novamente; `build.cmd` passou.
Alteração não instalada nem testada no hardware.

**Fonte posterior — estados de inicialização:** status selecionados de
CE/WMI/HTT/scan começam como não prontos, não como sucesso zero; o vdev exige sucesso
explícito do WMI INIT. Isso impede tratar uma etapa não executada como
sucesso. `build.cmd` passou; não instalado nem testado no hardware.

**v0.100.18:** pacote com status de inicialização fail-closed compilado e
assinado sem erros ou avisos; teste físico pendente. Continua diagnóstico,
sem abertura WDI persistente.


**Fonte posterior — bloqueio de nova abertura:** `NcmOpen` rejeita nova sonda
quando a parada já está sinalizada; o worker mantém sua própria verificação
para a corrida posterior. `build.cmd` passou; concorrência e fechamento WDI
não foram testados no hardware.

**Fonte posterior — status de datapath:** snapshots, anéis CE/datapath,
alocações e preparação RX agora começam como não prontos até serem
executados. `build.cmd` passou; a alteração não foi instalada nem exercitada
em hardware. Isso não implementa abertura persistente nem tráfego.

**Fonte posterior — teste de shutdown:** a mesma orquestração usada pela API
foi exercitada com callbacks simulados: falha preserva o proprietário e não
libera; sucesso libera uma vez e apaga o ponteiro. `test-resetguard.cmd` e
`build.cmd` passaram. Não houve teste do reset real nem integração WDI.

**Fonte posterior — operação de shutdown:** API recebe proprietário opaco,
exige worker encerrado e exclusão de concorrência, e mantém o ponteiro em
caso de falha de reset. `build.cmd` e teste offline da guarda passaram; a API
em si não foi exercitada, instalada ou ligada ao fechamento WDI.

**Fonte posterior — conclusão pendente:** a orquestração de shutdown só
libera em status zero; um retorno positivo como `STATUS_PENDING` preserva o
proprietário e vira erro. O reset também rejeita status informativo antes de
confirmar posse. Teste offline e `build.cmd` passaram; não testado em hardware
nem ligado ao fechamento WDI.

**Fonte posterior — worker encerrado:** a API de shutdown exige confirmação
explícita `1` antes de chamar reset ou liberação; testes simulados verificam
que `0` e valores inválidos preservam o proprietário sem chamar callbacks.
`test-resetguard.cmd` e `build.cmd` passaram. O indicador não realiza espera
nem prova sincronização; a integração e o teste WDI continuam pendentes.

**Fonte posterior — APIs de proprietário:** criação do conjunto e liberação
somente em posse do host expostas para futura integração. A liberação não
executa reset e rejeita posse DMA pendente. `build.cmd` e teste da guarda
passaram; APIs não chamadas pelo WDI nem testadas diretamente no hardware.

**Fonte posterior — término do worker:** no caminho com rundown adquirido,
callback e handle são preservados e a pendência é limpa antes de liberar a
proteção; não há acesso ao contexto após a liberação nesse caminho.
`build.cmd` passou. O caminho de aquisição recusada e a vida do contexto
permanecem dependentes do contrato WDI e não foram testados sob concorrência.

**Fonte posterior — remoção e reset:** o proprietário recebe o indicador de
remoção; se já sinalizado, a parada não inicia reset e mantém posse DMA.
Capturas diagnósticas finais também são puladas quando a remoção já foi
notificada. `build.cmd` passou; verificações não impedem remoção entre teste e
acesso MMIO, e corridas/remoção física não foram testadas.

**Fonte posterior — evidência após remoção:** leituras finais puladas recebem
sentinela `MAXULONG`, evitando registrar zero como medição. `build.cmd` e teste
de redação passaram; remoção física e o novo caminho não foram testados.

**Fonte posterior — início de recursos:** boot MHI e comando inicial foram
agrupados em `NcmBootResourcesStart`, que marca posse DMA antes da publicação
e não libera buffers em falha. `build.cmd` passou; rotina ainda usada apenas
pela sonda, sem integração WDI ou teste físico da extração.

**Fonte posterior — início QMI:** alocação do script e troca WLFW agrupadas
em `NcmBootResourcesStartQmi`, preservando o proprietário e a necessidade de
reset. `build.cmd` passou; a rotina continua usada apenas pela sonda e não
foi testada no hardware nem implementa serviço WDI persistente.

**Fonte posterior — conclusão síncrona:** boot, comando MHI e QMI convertem
status positivos não zero em não-pronto, sem promovê-los a sucesso. O reset
e a retenção DMA continuam obrigatórios. `build.cmd` passou; não instalado
nem testado em hardware.



**Fonte posterior — fases de inicialização:** proprietário verifica sequência MHI/QMI e marca parada somente após reset confirmado; falha de alocação QMI marca falha. `build.cmd` e `test-resetguard.cmd` passaram. Não instalado nem testado em hardware; não implementa serviço WDI persistente.

**Fonte posterior — rundown da sonda:** abertura adquire proteção antes de enfileirar e o worker a libera; falhas de abertura liberam a proteção. `build.cmd` passou. Sem teste de remoção concorrente, sem comprovação da vida do callback WDI e sem abertura persistente.

**Fonte posterior — falha de reset:** parada inicializa snapshot com sentinelas e evita leituras finais após falha, timeout ou remoção já notificada; não confirma posse DMA nesses casos. `build.cmd` e `test-resetguard.cmd` passaram; teste offline não exercita diretamente MMIO ou remoção concorrente. Sem instalação ou teste físico.

**Fonte posterior — espera de reset:** polling de EXECENV interrompe após notificação de remoção e distingue sentinela de leitura inválida de sucesso; falhas preservam DMA. `build.cmd` e `test-resetguard.cmd` passaram, sem teste direto do polling ou em hardware. Uma remoção entre verificação e MMIO ainda é possível.

**Fonte posterior — estado IPCR:** ao concluir QMI, a sonda preserva no proprietário cursores de evento/TX/RX e mapa de posse RX; reset confirmado invalida o snapshot. `build.cmd` passou. O snapshot ainda não é consumido ou testado diretamente, e não comprova retomada segura, serviço contínuo ou conectividade.

**Fonte posterior — limite do snapshot IPCR:** revisão identificou que a sonda não devolve slots do anel de eventos, aceita eventos além do RP informado e não mantém posse TX. Renomeado indicador para captura, não prontidão para retomar. Referência comparativa: Linux v6.12 drivers/bus/mhi/host/main.c, reciclagem e processamento do anel de eventos. `build.cmd` passou; sem serviço contínuo ou teste físico.

**Fonte posterior — ledger TX IPCR:** modelo independente limita ocupação, verifica conclusão em ordem e não limpa pendências sem confirmação explícita; `test-ipcrtx.cmd` e `build.cmd` passaram. Não conectado ao hardware, não distingue eventos antigos após reutilização de slot e não implementa reciclagem de eventos, sincronização ou serviço contínuo.

**Fonte posterior — buffers QMI TX:** sonda acompanha buffer grande por descritor não reutilizado e recusa sobrescrita até evento MHI TX correspondente, inclusive eventos aceitos pela heurística existente além do RP. `test-ipcrtx.cmd` e `build.cmd` passaram; teste offline cobre disponibilidade, não o fluxo DMA. Pode terminar em DEVICE_BUSY; eventos, heurística e alteração não validados no hardware. Ledger geral e reciclagem de eventos seguem sem integração.

**Fonte posterior — conclusão TX não especulativa:** corrigida a guarda anterior: evento além do RP informado não libera buffer QMI, embora a sonda ainda o examine para diagnóstico. Teste offline cobre evento não informado, inválido e duplicado; `test-ipcrtx.cmd` e `build.cmd` passaram. Pode causar DEVICE_BUSY quando RP não avança; sem teste físico, reciclagem ou serviço contínuo.

**Fonte posterior — confirmação tardia TX:** sonda revisita eventos já examinados além do RP quando o RP informado avança, reconhecendo conclusão TX apenas então. `build.cmd` passou; não há teste direto da revisão, nem teste físico. A sonda ainda pode falhar com DEVICE_BUSY antes de RP avançar; não há reciclagem de anel ou serviço persistente.

**Fonte posterior — espera de buffer TX:** antes de preparar próxima mensagem QMI, sonda verifica disponibilidade do buffer e continua processando eventos até conclusão ou timeout existente. `test-ipcrtx.cmd` e `build.cmd` passaram; teste cobre disponibilidade isolada, não integração nem hardware. Reciclagem do anel e serviço persistente continuam ausentes.

**Fonte posterior — posse RX IPCR:** evento RX além do RP informado não autoriza ler ou republicar o buffer; sonda aguarda avanço ou timeout. `build.cmd` e `test-ipcrtx.cmd` passaram, mas teste TX não exercita essa guarda. Pode impedir QMI quando writeback RP não avança; sem validação física, reciclagem do anel ou serviço WDI.

**Fonte posterior — teste da guarda RX:** comparação usada pela sonda foi isolada e testada para índices antes, iguais e além do RP. `test-ipcrtx.cmd` e `build.cmd` passaram; teste não simula DMA, MMIO ou o loop completo. Sem reciclagem de eventos nem conectividade.

**Fonte posterior — aritmética de reciclagem IPCR:** modelo de consumidor/WP testa avanço, wrap, vazio e estado inválido; `test-ipcrtx.cmd` e `build.cmd` passaram. Modelo isolado não valida RP físico, barreiras, doorbell ou impossibilidade de producer ultrapassar consumer. Não integrado ao loop nem testado em hardware.

**Fonte posterior — validação RP IPCR:** conversão de endereço para índice rejeita ponteiro fora da faixa ou desalinhado; sonda falha ao receber RP inválido em vez de inferir zero. `test-ipcrtx.cmd` e `build.cmd` passaram; teste de ponteiros é offline, sem validação de writeback real ou reciclagem de eventos.

**Fonte posterior — snapshot IPCR TX:** captura preserva cursor de confirmações e mapa de buffers QMI pendentes junto dos cursores/RX. `build.cmd` passou; snapshot não cobre todo TX, não foi testado diretamente e não habilita reciclagem ou retomada segura.

**Teste offline — wraps IPCR:** `test-ipcrtx.cmd` passou com 1.000 ciclos combinados de conclusão TX e avanço circular, preservando invariante do modelo. Não exercita descritores reais, DMA, MMIO ou concorrência; reciclagem real e serviço WDI permanecem pendentes.

**Fonte posterior — reciclagem de eventos IPCR na sonda:** processamento limitado ao RP validado, avanço circular e publicação do WP/doorbell após cada evento; sem consumo especulativo. `test-ipcrtx.cmd` e `build.cmd` passaram, mas o teste cobre apenas aritmética, não MMIO, DMA ou integração. Não instalado nem testado no hardware; ainda não há serviço contínuo nem abertura WDI.

**Fonte posterior — contexto inicial do reciclador:** sonda exige base, tamanho e WP iniciais esperados antes de reciclar. `test-ipcrtx.cmd` e `build.cmd` passaram; teste não exercita essa validação nem publicação MMIO. Sem instalação, teste físico ou serviço WDI persistente.

**v0.100.19 — pacote diagnóstico:** compilado e assinado em diretório separado; Inf2Cat sem erros ou avisos e catálogo verificado. Ainda não instalado nem testado em hardware; não oferece abertura WDI nem conectividade. Um diretório de saída alternativo evita sobrescrever pacote de teste anterior.

**v0.100.19 — sonda física:** instalação e reinício retornaram 0; versão selecionada 0.100.19.0, código do dispositivo 10. Sonda registrou 28 comandos QMI e 28 respostas, 67 eventos IPCR, zero especulativos, reset 0 e buffers liberados 1. Sem wrap do anel, teste de falha de reset, WDI persistente ou internet. Coletor ajustado para não repetir arrays brutos na saída JSON.

**Fonte posterior à v0.100.19 — mapa TX IPCR:** HELLO, RESUME e QMI marcam descritores pendentes antes do doorbell; eventos correspondentes os limpam e o mapa integra o snapshot. `build.cmd` passou. Não instalado nem testado fisicamente; não prova semântica de conclusões cumulativas ou retomada e não implementa WDI persistente.

**Fonte posterior à v0.100.19 — cursor de eventos:** snapshot diagnóstico preserva estado do reciclador IPCR junto da posse TX/RX. `build.cmd` passou; não instalado nem testado diretamente e não autoriza retomada ou implementa serviço WDI.

**Fonte posterior à v0.100.19 — estado IPCR no proprietário:** mapas TX/RX e reciclador passam a ser atualizados diretamente no proprietário durante a troca QMI, também em caminhos de falha. `build.cmd` passou; não instalado, sem teste físico ou sincronização, cursores ainda locais e sem serviço persistente.

**Fonte posterior à v0.100.19 — cursores IPCR:** índices TX/RX atualizados diretamente no proprietário durante a troca, inclusive se falhar. `build.cmd` passou; mudança não instalada nem testada no hardware, não implementa serviço contínuo nem sincronização WDI.

**v0.100.20 — pacote diagnóstico:** build e assinatura concluídos; Inf2Cat sem erros ou avisos. Inclui mapas e cursores IPCR no proprietário; teste físico pendente, sem serviço WDI persistente nem conectividade.

**v0.100.20 — sonda física:** instalação e reinício 0; versão selecionada 0.100.20.0 e código 10. Sonda: QMI 28/28, 67 eventos IPCR, zero especulativos, reset 0 e buffers liberados 1. Exercita caminho normal dos mapas/cursores; não comprova wrap, conclusões cumulativas, falha de reset, serviço WDI ou conectividade.

**Fonte posterior à v0.100.20 — consistência TX:** término QMI rejeita mapas com buffer duplicado, sem descritor pendente ou além do cursor. `test-ipcrtx.cmd` e `build.cmd` passaram; não instalado, sem teste físico e sem serviço WDI persistente.

**v0.100.21 — serviço IPCR temporizado:** após conclusão QMI, sonda continua reciclando e atendendo eventos por 5 s antes das demais etapas; parada/erro preservam caminho de reset. Build, assinatura e Inf2Cat passaram; sem teste físico, abertura WDI persistente ou conectividade.

**v0.100.21 — sonda física:** pacote selecionado, instalação retornou 259 (já instalado), reinício 0; QMI 28/28, 68 eventos IPCR, status e reset 0, liberação indicada, dispositivo código 10. Sucesso inclui espera IPCR configurada de 5 s, não medida separadamente. Sem wrap, prova de falha de reset, serviço WDI ou conectividade.

**Fonte posterior à v0.100.21 — preparação de boot:** preparação PCI, imagem, memória WLFW, boot DMA e BHI agrupada no proprietário; liberação da imagem permanece no chamador. `build.cmd` passou; rotina ainda é interna à sonda, não instalada e sem teste físico ou serviço WDI persistente.

**Fonte posterior à v0.100.21 — eventos IPCR inválidos:** sonda falha antes de reciclar conclusão TX/RX não reconhecida, preservando obrigação de reset. `build.cmd` passou; sem teste direto, físico ou validação de todos os códigos MHI.

**Fonte posterior à v0.100.21 — teste de conclusão IPCR:** classificador usado pela sonda verifica posse, códigos TX/RX e limite RX; testes offline e `build.cmd` passaram. Não testa MMIO/DMA, sem instalação ou serviço WDI persistente.

**v0.100.22 — pacote diagnóstico:** preparação de boot agrupada e rejeição fail-closed de eventos IPCR inválidos; build, assinatura e Inf2Cat passaram. Teste físico pendente; sem serviço WDI persistente nem conectividade.

**Fonte posterior à v0.100.22 — checagem do serviço:** passo IPCR verifica cancelamento antes de MMIO e rejeita MHI desconectado ou SYSERR antes de acessar cursores. `build.cmd` passou; sem teste direto ou físico, não sincroniza teardown nem implementa serviço contínuo.

**Fonte posterior à v0.100.22 — publicação IPCR:** avanço, barreira, WP e doorbell agrupados em rotina interna usada pela sonda após processar evento. `test-ipcrtx.cmd` e `build.cmd` passaram; teste não cobre MMIO, sincronização ou serviço WDI.

**Fonte posterior à v0.100.22 — repostagem RX IPCR:** preparação de descritor, posse, avanço e doorbell foram agrupados em rotina interna compartilhável, chamada pela sonda. `build.cmd` passou; sem teste direto de MMIO ou hardware, serviço WDI ainda ausente.

**Fonte posterior à v0.100.22 — atendimento RX IPCR:** processamento de conclusão, inspeção QRTR, resposta e repostagem reunidos em passo interno usado pela sonda; o quadro não é mantido após repostagem. `build.cmd` passou; sem teste físico, serviço WDI ou sincronização.

**Fonte posterior à v0.100.22 — conclusão TX IPCR:** atualização de posse do descritor e buffer QMI reunida em função testada para conclusão, duplicação e índices inválidos; sonda a utiliza. `test-ipcrtx.cmd` e `build.cmd` passaram; sem teste físico ou serviço WDI persistente.

**Fonte posterior à v0.100.22 — passo de evento IPCR:** processamento de evento confirmado, validação TX/RX, atendimento e reciclagem agrupados em passo interno chamado pela sonda. `build.cmd` passou; passo não testado diretamente nem em hardware, e ainda exige serviço contínuo e sincronização WDI.

**Fonte posterior à v0.100.22 — passo de serviço IPCR:** checagem MHI, leitura RP e processamento do lote foram agrupados em rotina interna reutilizável, com cancelamento entre eventos. `build.cmd` passou; ainda executada pela sonda, sem teste direto de lote, sincronização ou serviço WDI.

**Fonte posterior à v0.100.22 — passo IPCR pós-QMI:** sonda invoca lote de serviço usando estado do proprietário após QMI, apenas em fase válida e sem remoção já notificada. `build.cmd` passou; não instalado nem testado no hardware, sem worker contínuo ou integração WDI.

**Fonte posterior à v0.100.22 — serviço pós-QMI:** sonda repete lote IPCR no proprietário por 5 s após retorno de QMI, interrompendo em cancelamento ou erro e preservando teardown existente. `build.cmd` passou; não instalado nem testado fisicamente, não é worker WDI persistente.

**Fonte posterior à v0.100.22 — serviço IPCR durante CE2:** a espera diagnóstica CE2/WMI chama o serviço IPCR do proprietário no mesmo worker e encerra a espera em falha. `build.cmd` passou; não instalado nem testado fisicamente, não cobre toda inicialização nem cria serviço WDI persistente.

**v0.100.23 — pacote diagnóstico:** serviço IPCR durante espera CE2/WMI e extrações de serviço incluídos; build, assinatura e Inf2Cat sem erros/avisos. Não instalado nem testado fisicamente, sem abertura WDI ou conectividade.

**Fonte posterior à v0.100.23 — publicação TX IPCR:** descritor, pacote e posse registrados antes da barreira e publicação do WP nos envios QMI e RESUME; `build.cmd` e `test-ipcrtx.cmd` passaram. Não incluída na v0.100.23 nem validada em hardware; o teste offline não verifica ordenação DMA.

**v0.100.23 — teste físico:** instalação e reinício retornaram 0; QMI 28/28, 68 eventos IPCR, status IPCR/reset 0 e liberação indicada. Adaptador segue código 10. Métricas da espera CE2/WMI ainda não verificadas; não prova serviço WDI, associação ou tráfego.

**v0.100.23 — métricas CE2/WMI:** evidência de 59.548 bytes com marcador de privacidade validado; WMI INIT e ECHO pós-init 0, espera CE2 30.184 ms, 46 eventos e ECHO confirmado. Start/stop/delete individuais 0, porém status agregado vdev 0x103; não afirmar conclusão agregada nem conectividade.

**v0.100.23 — interpretação do status vdev:** revisão de `NcmProbeStationVdev` mostrou atribuição incondicional de STATUS_PENDING após o caminho de scan/espera; o resultado do ciclo CE2 é registrado separadamente. Não interpretar o status agregado como falha confirmada nem como sucesso agregado.

**Fonte posterior à v0.100.23 — exclusão IPCR/shutdown:** gate atômico recusa lote simultâneo ou shutdown durante lote; após falha de shutdown, bloqueia novo serviço e permite tentar shutdown novamente. `build.cmd` e teste preexistente `test-resetguard.cmd` passaram; gate não testado diretamente, não garante vida do ponteiro nem join, e não está integrado ao WDI.

**Fonte posterior à v0.100.23 — teste do gate:** `test-servicegate.cmd` executou as mesmas operações Interlocked do driver com duas threads e eventos, verificando exclusão durante serviço, bloqueio após falha e nova tentativa; passou. `build.cmd` passou. Não testa sincronização em kernel, posse de objeto, reset real, DMA ou abertura/fechamento WDI.

**Fonte posterior à v0.100.23 — worker diagnóstico IPCR:** exercício limitado de 5 s transferido a system thread que consulta parada existente; trabalho pai aguarda objeto de thread antes de seguir ao teardown. Em falha de referência/espera, espera sinal de último uso dos recursos e retém contexto do worker. `build.cmd` e `test-servicegate.cmd` passaram; sem teste do worker em kernel/hardware, sem serviço contínuo ou integração WDI.

**v0.100.24 — pacote diagnóstico:** compilado e assinado; Inf2Cat sem erros ou avisos. Inclui system thread para exercício IPCR limitado e gate de serviço; ainda não instalado nem testado no hardware.

**v0.100.24 — teste físico:** instalação e reinício 0; QMI 28/28, 68 eventos IPCR, status IPCR e final 0, reset 0 e liberação indicada. Caminho de sucesso inclui execução e espera do worker diagnóstico; duração não medida e cancelamento/falhas não exercitados. Adaptador permanece código 10; sem WDI persistente ou conectividade.

**Fonte posterior à v0.100.24 — parada do worker diagnóstico:** controlador sinaliza evento de parada após janela limitada e aguarda término da thread antes do teardown; worker espera nesse evento entre lotes e também observa cancelamento externo. `build.cmd` e teste preexistente `test-servicegate.cmd` passaram; evento e cancelamento não testados em kernel/hardware, não é serviço WDI contínuo.

**v0.100.25 — pacote diagnóstico:** compilado e assinado; Inf2Cat sem erros ou avisos. Inclui evento explícito de parada do worker e espera de término antes do teardown; não testado em hardware nem WDI.

**v0.100.25 — teste físico:** instalação e reinício 0; QMI 28/28, 68 eventos IPCR, status IPCR/final 0, reset 0 e liberação indicada. Caminho de sucesso inclui parada temporizada do worker por evento e espera por término; duração não medida independentemente, cancelamento externo e falhas não exercitados. Adaptador segue código 10, sem WDI persistente ou conectividade.

**Fonte posterior à v0.100.25 — ciclo do worker:** início e parada/join separados em rotinas internas usadas pela sonda; falha de espera retém contexto e handle após último uso dos recursos. `build.cmd` e teste preexistente `test-servicegate.cmd` passaram; novas rotinas não testadas diretamente ou em hardware, não são integração WDI.

**v0.100.26 — pacote diagnóstico:** build e assinatura concluídos, Inf2Cat sem erros/avisos; contém separação interna do início e parada/join do worker. Ainda não instalado nem testado fisicamente.

**v0.100.26 — teste físico:** instalação e reinício 0; QMI 28/28, 68 eventos IPCR, status IPCR/final 0, reset 0 e liberação indicada. Caminho normal inclui início e parada/join extraídos; não testa cancelamento externo, falhas ou concorrência. Adaptador segue código 10 e sem conectividade.

**Fonte posterior à v0.100.26 — guarda do worker:** proprietário marca worker ativo antes da criação e só libera marca após join; recusa segundo worker e reset/shutdown/liberação host-owned enquanto ativo, retendo DMA no caminho diagnóstico de falha. `build.cmd` e teste preexistente `test-resetguard.cmd` passaram; guarda nova não testada diretamente e não substitui serialização da vida do proprietário nem integração WDI.

**Fonte posterior à v0.100.26 — teste da guarda do worker:** operações Interlocked compartilhadas com driver testadas com duas threads: segundo start recusado, marca mantida após término até join e novo start permitido após liberação. `test-servicegate.cmd` e `build.cmd` passaram; não testam APIs de reset integradas, kernel, DMA ou WDI.

**Fonte posterior à v0.100.26 — API do worker IPCR:** início e parada/join expostos em `mhiboot.h` com proprietário opaco, contrato de vida serializado e verificação prévia de QMI-ready/remoção. `build.cmd` e teste preexistente `test-servicegate.cmd` passaram; API ainda não exercitada por WDI ou diretamente em kernel; QMI-ready não significa WDI-ready.

**Fonte posterior à v0.100.26 — API de boot QMI:** `NcmBootResourcesBringupQmi` compõe preparação, MHI e QMI para integração futura, inicializa evidências e preserva proprietário em sucesso/falha; cabe ao chamador serializar, redigir evidências e liberar apenas com posse segura. `build.cmd` e teste preexistente `test-resetguard.cmd` passaram; API não chamada pelo WDI nem testada diretamente ou em hardware; sucesso QMI não é prontidão Wi-Fi.

**Fonte posterior à v0.100.26 — correções da API QMI:** tamanho SBL do vetor movido à preparação compartilhada; API inicializa board ID padrão e sentinelas, verifica parada e offsets do hardware. `build.cmd` e teste preexistente `test-resetguard.cmd` passaram; API não exercitada diretamente em hardware, nem integrada ao WDI.

**v0.100.27 — sonda opt-in Lifecycle:** work item WDI chama APIs QMI e worker, aguarda e executa liberação host-owned ou reset/shutdown; incerteza retém recursos. `build.cmd`, teste preexistente da guarda, assinatura e Inf2Cat passaram. Não testada fisicamente; abertura continua falhando, sem WDI persistente.

**v0.100.27 — teste físico Lifecycle:** solicitação 2 e perfil correspondente; instalação/reinício 0, QMI 28/28, 68 eventos IPCR, status/final/reset 0 e liberação indicada. Caminho normal inclui APIs de boot QMI, worker, join e shutdown no work item WDI; 5 s não medidos independentemente. Cancelamento, falhas e concorrência não exercitados; adaptador segue código 10, sem conectividade.

**Fonte posterior à v0.100.27 — observação do worker:** API consulta thread sem bloquear e só lê resultado após término; sonda Lifecycle consulta durante espera, interrompendo em erro, término ou parada externa, e ainda executa join antes do reset. `build.cmd` e teste preexistente `test-servicegate.cmd` passaram; nova API não testada diretamente em kernel/hardware, sem abertura/fechamento WDI persistente.

**Fonte posterior à v0.100.27 — resultado fail-closed do worker:** sonda rejeita como não pronto worker observado terminado antes de solicitar parada, mesmo se retornar sucesso, e não mascara cancelamento externo como sucesso. `build.cmd` e teste preexistente `test-servicegate.cmd` passaram; condições novas não testadas diretamente em kernel/hardware e não estabelecem prontidão WDI.

**Fonte posterior à v0.100.27 — WMI no proprietário Lifecycle:** API diagnóstica serializada configura DP/CE e chama sonda WMI/HTT no proprietário QMI antes do worker IPCR; recusa worker simultâneo/repetição e exige WMI INIT e ECHO. `build.cmd` e teste preexistente `test-resetguard.cmd` passaram; etapa ainda não testada em hardware, não cria serviço WDI persistente e o vdev de diagnóstico é encerrado.

**v0.100.28 — pacote Lifecycle:** build e assinatura concluídos, Inf2Cat sem erros/avisos; inclui etapa diagnóstica DP/CE/WMI/HTT após QMI. Ainda não instalado nem testado fisicamente; não implementa abertura WDI persistente.

**v0.100.28 — teste físico Lifecycle:** instalação/reinício 0, QMI 28/28, 68 eventos IPCR, status/final/reset 0 e liberação indicada. Evidência redigida e layout verificados: DP/CE/HTT, WMI INIT/ECHO, scan e start/stop/delete vdev 0; CE2 30.172 ms, 43 eventos, ECHO confirmado. Worker IPCR executado após etapa diagnóstica; adaptador segue código 10, sem WDI persistente ou conectividade.

**Fonte posterior à v0.100.28 — guarda WMI:** ciclo diagnóstico exige oito status exatamente zero e quatro confirmações explícitas antes do sucesso. `test-wmiinit.cmd` verificou cada status pendente, confirmações ausentes/inválidas e entradas nulas; `build.cmd` passou. Não instalado nem testado em hardware; não fornece WDI persistente.

**Fonte posterior à v0.100.28 — serviço CE2 no worker:** após diagnóstico WMI confirmado, worker processa até 32 conclusões CE2 por lote, contabiliza créditos e recicla descritores antes de voltar ao IPCR; erros ou cancelamento encerram o worker. `build.cmd`, `test-cerxstate.cmd` e `test-wmiinit.cmd` passaram; integração DMA/MMIO não testada em hardware, quadros ainda não são indicados ao WDI nem existe serviço persistente completo.

**v0.100.29 — pacote Lifecycle:** build, assinatura e Inf2Cat sem erros/avisos; worker atende IPCR e lotes CE2 após WMI diagnóstico. Não instalado nem testado em hardware; sucesso sem contagem de conclusões não provará reciclagem CE2.

**v0.100.29 — teste físico Lifecycle:** instalação/reinício 0, QMI 28/28, 68 eventos IPCR, status/final/reset 0 e liberação indicada. Caminho normal inclui serviço CE2/IPCR do worker após WMI; sem contagem de conclusões CE2 nesse período, não comprova reciclagem CE2. Adaptador segue código 10, sem WDI persistente ou conectividade.

**v0.100.30 — instrumentação CE2:** worker conta lotes, conclusões e repostagens, disponibilizando escalares após join; coletor limpa métricas anteriores e aceita somente revisão conhecida. Build, teste CE2, assinatura e Inf2Cat passaram. Não testado fisicamente; não implementa abertura WDI persistente.

**v0.100.30 — teste físico Lifecycle:** instalação/reinício 0, QMI 28/28, status/final/reset 0, liberação indicada; após join, métricas revisão 1 registraram 400 lotes CE2, 14 conclusões e 14 repostagens. Adaptador segue código 10; não comprova wrap, falha de reset, indicação WDI ou conectividade.

**Fonte posterior à v0.100.30 — callback BSS:** worker filtra endpoint e valida beacon/probe response antes de repostar CE2; callback calcula qualidade 0–100 pelo RSSI e usa indicação BSS existente. `build.cmd` e `test-bssindication.cmd` passaram, incluindo sucesso e beacon inválido no mock. Callback ainda não ligado no hardware, sem porta WDI ou abertura persistente.

**v0.100.31 — indicação BSS no worker:** worker Lifecycle recebe `NcmWdiIndicateBeaconSink` com adaptador/porta 0 e scratch de 2048 bytes não paginado, liberado somente após join; contagem `bssIndicated` registrada nas métricas após join e lida pelo coletor (20 bytes, revisão 1). `build.cmd`, `test-bssindication.cmd`, assinatura e Inf2Cat passaram. Indicações em erro não interrompem o serviço; ainda não testado fisicamente, sem abertura WDI persistente.

**v0.100.32 — abertura persistente e fechamento sincronizado:** `NcmOpenStartSession` inicia boot QMI, WMI e worker com sink BSS em porta 0, publica sessão e conclui abertura com sucesso; `NcmClose` faz join do worker, grava `Ncm865CloseMetrics` (escalares) e libera DMA somente após posse host-owned ou reset confirmado, retendo em falha. Worker libera rundown próprio como último acesso (cobre remoção surpresa). `build.cmd`, `test-bssindication.cmd`, `test-resetguard.cmd`, assinatura e Inf2Cat passaram. Não testado no hardware; sem TAL TX/RX, associação ou tráfego; remoção surpresa vaza sessão (documentado, objetos pequenos) em vez de arriscar use-after-free.

**v0.100.33 — TAL TX/RX:** `tal.c`/`tal.h` com contexto próprio, validação de `NDIS_WDI_DATA_API` (tipo/revision/size) e tabela completa de 25 handlers do WDK 19041; `TalTxRxStart` aceita configuração com `MaxOutstandingTransfers=1`; TX/RX de quadros e `TxAbort`/`RxStop` retornam NOT_SUPPORTED (falha fechada) com contadores escalares. `build.cmd` (com `tal.obj`) e assinatura/Inf2Cat sem erros. Não testado em hardware; capabilities OID ainda NOT_SUPPORTED, então a inicialização WDI falha depois do TAL; sem associação ou tráfego.

**v0.100.34 — capacidades do adaptador:** `wdicaps.c` serializa WDI_TLV_INTERFACE_ATTRIBUTES (capacidades 0xF: 51 bytes, MAC LAA por boot) e WDI_TLV_STATION_ATTRIBUTES (0x11: 45 bytes; unicast 0x13: Open+None/CCMP, RSNA+CCMP, RSNA_PSK+CCMP; multicast 0x14: None+CCMP); resposta síncrona no OID com cabeçalho WDI de 12 bytes. `wdi.WdiVersion` fixado em 1.0.21 para casar o schema. `test-wdicaps.cmd` (walk de TLVs e capacidade insuficiente) e `build.cmd`/assinatura/Inf2Cat passaram. Não testado no hardware; features conservadoras, sem associação ou tráfego.

**Bloqueio físico recorrente:** terceira tentativa de teste físico (v0.100.34, `run-persistent-test.ps1`) cancelada no UAC pelo usuário (2026-12-14 ~05:3x). Nenhum teste da v0.100.32–34 executado no hardware; as versões permanecem apenas build/offline. Próximo teste físico requer aprovação explícita do UAC com o comando registrado no handoff.

**v0.100.35 — correções do OID de capacidades:** usa sizeof(WDI_MESSAGE_HEADER), preserva a transação, aceita OID método, informa tamanho integral, inclui TLV de versão e corrige pares multicast; teste offline verificou sentinelas em todos os tamanhos curtos. Build, assinatura e Inf2Cat passaram; sem resultado físico.

**v0.100.35 — teste físico:** instalação/reinício 0, código PnP 10, ProblemStatus 0xC0000001 e CloseMetrics ausentes. Leitura inicial BHI válida; fase da falha não identificada.

**v0.100.36 — diagnóstico de abertura:** métricas escalares registram etapa e status; coletor lê antes da desativação e preserva falhas de fechamento. Build, assinatura, Inf2Cat e parser PowerShell passaram.

**v0.100.36 — teste físico:** instalação/reinício 0; etapa 6 status 0, worker/join/liberação 0, 1 lote CE2, zero conclusões/repostagens/BSS. PnP 10 após abertura e reativação, 22 após desativar. Sem conectividade.

**v0.100.37 — diagnóstico de OIDs:** contagem/status de capacidades e primeiro OID não suportado, publicados no fechamento e lidos pelo coletor; build, assinatura, Inf2Cat e parser PowerShell passaram.

**v0.100.37 — teste físico:** etapa 6/status 0, worker/join/liberação 0; PnP 10. Zero chamadas de capacidades e nenhum OID rejeitado registrado; etapa de falha ainda não demonstrada.

**v0.100.38 — TAL:** alocação recebe handle NDIS do adaptador, API com prefixo compatível aceita, tabela de saída limitada à revisão anunciada e métricas TAL coletadas no fechamento. Build, assinatura e Inf2Cat passaram.

**v0.100.38 — teste físico:** instalação/reinício 0, abertura etapa 6/status 0, fechamento/join/liberação 0, TAL revisão 2/status 0. Uma consulta de capacidades retornou 0 no miniport; nenhum OID rejeitado registrado. PnP 10 / 0xC0000001, sem conectividade.

**v0.100.39 — capacidades de rádio:** adicionadas banda 2,4 GHz (canais 1–11, 20 MHz) e PHY ERP; teste do serializador, build, assinatura e Inf2Cat passaram. Teste físico pendente.

**v0.100.40 — taxas ERP e fechamento:** taxas marcadas TX/RX com limite de 54 Mb/s. Descarte/fechamento não avançam após join falho; fechamento reporta falha de join ou liberação e conserva a sessão. Teste do serializador, build, assinatura e Inf2Cat passaram. Sem validação física da versão ou do caminho de falha.

**v0.100.39 — teste físico:** instalação/reinício 0, abertura etapa 6/status 0, TAL revisão 2/status 0, uma resposta de capacidades com status 0 e nenhum OID rejeitado. Worker/join/liberação 0, um lote CE2, zero conclusões, repostagens ou BSS. PnP código 10; sem conectividade.

**v0.100.40 — teste físico:** instalação/reinício 0, abertura etapa 6/status 0, TAL revisão 2/status 0, uma resposta de capacidades com status 0, nenhum OID rejeitado e join/liberação 0. PnP 10; não exercitou falha de join nem de reset.

**v0.100.41 — datapath:** análise estática de WdiWiFi.sys 10.0.19041.5794 com PDB correspondente: SetFirmwareCapabilitiesProperties (RVA 0x29BA0) copia os parâmetros somente quando o bloco está presente; StartDataPath (0x27AA8) passa MaxNumPeers ao agendador e CTxMgr::Initialize (0x114EC) rejeita zero peers. OnJobStepCompleted (0x3F840) processa capacidades e configuração antes do início do datapath. Acrescentados os TLVs 0xB8/0xB9 e o contador TalStartCalls. Build, assinatura, Inf2Cat e testes offline passaram. O ponto efetivo da falha ainda precisa de evidência física.

**v0.100.41 — teste físico:** instalação/reinício 0, PnP 10, abertura etapa 3 (MHI/QMI) status 0xC0000185; sem sessão publicada, métricas de fechamento ou OID. Não validou os atributos de datapath.

**v0.100.42 — comprimento WDI:** metadados de WdiWiFi.sys 10.0.19041.5794 (RVA 0xCBE78) especificam 44 bytes para WDI_TLV_STATION_CAPABILITIES em WDI 1.0.21; ParseSimpleContainer (0xC2204) exige igualdade de comprimento. Removido byte adicional de disconnected standby. Teste do serializador, build, assinatura e Inf2Cat passaram.

**v0.100.43 — formato dos algoritmos:** metadados em WdiWiFi.sys 10.0.19041.5794 (RVA 0xCBE48) definem entradas de 8 bytes (dois UINT32) para TLVs 0x13 e 0x14; o parser exige múltiplo desse tamanho. Corrigidos os dois serializadores; verificados individualmente os três pares em cada lista. Tabelas locais também confirmaram comprimentos de banda, PHY e datapath. Build, assinatura e Inf2Cat passaram; teste físico pendente.

**v0.100.42 — teste físico:** instalação/reinício 0, PnP 10; MHI/QMI etapa 3/status 0xC0000185, sem métricas de fechamento ou OID. Não exercitou o parser WDI.

**v0.100.44 — evidência de abertura:** preserva o formato antigo no coletor e publica somente status de MHI/comando/IPCR/RDDM/descarte e progresso QMI. Inclui as correções WDI da v0.100.43, que não foi instalada separadamente. Build, assinatura, Inf2Cat e parser PowerShell passaram.

**v0.100.44 — teste físico:** instalação/reinício 0, PnP 10; MHI e comando 0, QMI com três respostas e próximo passo 4 (TargetCap ainda depende de MEM_READY), status agregado 0xC0000185. Descarte/reset/liberação 0. IpcrStatus ficou no sentinela porque o caminho persistente não preenchia esse campo; RDDM ainda não era lido após falha de QMI.

**v0.100.45 — diagnóstico pós-QMI:** grava o status IPCR real, contadores QMI e MEM_READY. Em erro de sistema e com receptor RDDM armado, lê a área antes do reset e extrai apenas a asserção numérica, sem persistir bytes de firmware. Build, assinatura, Inf2Cat, parser PowerShell e test-rddmassert.cmd passaram.

**v0.100.45 — teste físico:** instalação/reinício 0; MHI/comando 0, IPCR 0xC0000185, QMI 4 enviados/3 recebidos e MEM_READY=0. RDDM status 0, assert função 0x018AE920, chamador 0x01841D2C, linha 2137, consistente com o evento antes registrado. Descarte/reset/liberação 0; PnP 10. Sem conectividade.

**v0.100.46 — comparação WLFW:** abertura persistente usa o ramo existente de alocação contígua por segmento durante RESPOND_MEM; a sonda independente mantém a arena. Imagem do firmware e formato QMI mantidos; teste de limites DMA, build, assinatura e Inf2Cat passaram. Hipótese de efeito da alocação ainda sem teste físico.

**v0.100.46 — último teste antes da pausa:** instalação/reinício 0, MHI/comando 0; QMI etapa 3, três pedidos enviados e três respostas. A preparação de RESPOND_MEM retornou 0xC000009A antes de publicar a resposta; MEM_READY=0, sem captura RDDM ou métricas de OID/fechamento. Descarte 0; código PnP 10 após reativação. Firmware e regdb idênticos aos da v0.100.45. Testes offline de limites DMA, guarda de reset e serializador WDI passaram; sem associação, IP ou tráfego pela NCM865. Nenhum novo teste físico após este resultado.

**v0.100.47 — diagnóstico e teste físico:** métrica de abertura revisão 4 registra o status de alocação WLFW, índice da região e etapa de falha. Build, assinatura e Inf2Cat passaram. Instalação/reinício 0; a chamada de alocação contígua da região 1 falhou com `0xC000009A`. MHI/comando 0, QMI 3/3, `RESPOND_MEM` ausente, descarte 0 e PnP código 10.

**v0.100.48 — pacote de comparação:** cada região volta a usar a faixa inteira abaixo de 4 GiB, em ordem de solicitação, com espaço adicional suficiente para alinhar o início a 64 KiB. A arena da sonda independente continua disponível. Firmware e regdb iguais aos da v0.100.46. Build, assinatura, Inf2Cat e testes `test-wlfwrange.cmd`, `test-resetguard.cmd` e `test-wdicaps.cmd` passaram.

**v0.100.48 — teste físico:** instalação/reinício 0, QMI 28/28, `MEM_READY=1`, abertura etapa 6/status 0. Uma consulta de capacidades e uma chamada de início do TAL. Primeira rejeição `OID_WDI_SET_ADAPTER_CONFIGURATION` (`0xE4400055`). Join/reset/liberação 0, PnP código 10. Sem associação ou tráfego.

**v0.100.49 — configuração WDI:** handler para `OID_WDI_SET_ADAPTER_CONFIGURATION` valida limites dos TLVs e responde com o mesmo cabeçalho de transação. O mapa de barras é processado pelo Windows, conforme a documentação do OID. Build, assinatura e Inf2Cat passaram.

**v0.100.49 — teste físico:** QMI 28/28, `MEM_READY=1`, abertura etapa 6, join e liberação 0. O OID de configuração continuou como primeira rejeição. PnP código 10.

**v0.100.50 — diagnóstico:** a métrica do OID revisão 4 registra status e tipo do TLV recusado, sem persistir seu conteúdo. Build, assinatura, Inf2Cat, parser do coletor e 26 testes offline passaram. Na abertura física, QMI 28/28, `MEM_READY=1`, etapa 6/status 0. A configuração retornou `0xC00000BB` no TLV `0x00B1`.

**v0.100.51 — configuração WDI:** aceita o campo de detecção de perda de alcance (`0x00B1`, UINT32) e valida a lista de bandas proibidas; rejeita uma configuração que proíba a única banda anunciada. Ainda não há monitor de alcance para estação associada. Build, assinatura e Inf2Cat passaram.

**v0.100.51 e v0.100.52 — testes físicos:** QMI 28/28, `MEM_READY=1`, abertura etapa 6/status 0, configuração WDI aceitou e a primeira rejeição avançou para `OID_WDI_TASK_CREATE_PORT`. PnP código 10 e release 0. A v0.100.52 reduziu a espera CE2 na abertura normal de 30 s para 1 s, manteve as confirmações e passou a somente indicar BSS de uma porta WDI registrada.

**v0.100.53 — ECHO no caminho persistente:** nova troca depois do descarte do vdev da sonda verifica consumo CE3 e resposta CE2 antes de publicar a abertura. Build, assinatura e Inf2Cat passaram. Uma abertura física parou no QMI com `0xC0000185`; após reativação houve QMI 28/28, etapa 6 e rejeição em `OID_WDI_TASK_CREATE_PORT`, o que exercitou o novo ECHO.

**v0.100.54 — porta STA:** recebe tarefas WDI, enfileira um comando de porta por vez no worker e preserva a transação na indicação de conclusão. Create espera consumo CE3; delete exige consumo CE3 e o evento do firmware. Pluga a porta criada à indicação BSS. Build, assinatura e Inf2Cat passaram. Associação, chaves e quadros TAL continuam pendentes.

**v0.100.54 — teste físico:** a abertura medida registrou QMI 4 enviados/3 respondidos, `MEM_READY=0`, RDDM com asserção 2137 e reset/liberação 0. Depois da reativação, a abertura chegou à etapa 6, PnP código 0 e o serviço WLAN reconheceu a interface desconectada. A consulta do cache WLAN retornou zero redes e a interface não tinha gateway. Criar a porta foi exercitado no caminho normal. A exclusão ainda requer observação física.

**v0.100.55 — recuperação WLFW:** após falha específica ao negociar a memória, tenta uma vez com a arena reservada antes do boot, após confirmar reset e liberação do proprietário anterior. Registra a falha inicial e o resultado do reset. Build, assinatura, Inf2Cat e parser do coletor passaram. A instalação configurou o novo INF, mas o SetupAPI parou em `Query-remove` da instância ativa. A troca efetiva do binário e a recuperação continuam pendentes.

**v0.100.56 — varredura WDI:** pacote compilado e assinado. Encaminha pedidos compatíveis de varredura passiva de 2,4 GHz para o worker WMI, indica BSS ao Windows e aguarda evento de conclusão para a sessão; o caminho de aborto da tarefa ainda está pendente. TAL confirma a parada das filas vazias. Hardware ainda pendente pela operação PnP anterior.

**Preparação do reinício:** a atualização da v0.100.55 expirou no SetupAPI com `0xCFFFFFFF`; o log indicou necessidade de reiniciar o dispositivo. A v0.100.56 foi adicionada ao repositório de drivers sem solicitar outra remoção da instância. Após autorização do usuário, foi agendado um teste único da v0.100.56 após o reinício, com registro em `build/test-0.100.56/post-restart-result.json`. O teste conta redes sem registrar nomes.

**v0.100.56 — tentativa pós-reinício:** o teste único terminou com `InstallExit=0` e `device missing`. A instância histórica ficou `CM_PROB_PHANTOM` e a porta downstream PCIe estava presente, sem filhos ativos. Nova detecção PnP e reinício da porta dedicada (retorno 0) mantiveram a NCM865 ausente. Não houve carga do miniport, varredura ou tráfego nessa tentativa.

**v0.100.56 — teste físico após corte de alimentação:** PCIe voltou e o Windows carregou a v0.100.56 com PnP código 0. QMI 28/28, etapa 6, sem tentativa alternativa WLFW. Pedido explícito `WlanScan` retornou sucesso; consulta após 7 s contou três redes sem gravar nomes. Interface desconectada e sem gateway. Enumeração, abertura, porta STA e varredura WDI estão demonstradas neste boot.

**v0.100.57 — sonda de associação:** seleciona candidato WPA2-PSK/CCMP em memória, aplica as regras do rádio para TX, cria o peer, inicia o vdev, envia autenticação e associação e exige conclusão de DMA e resposta 802.11. Para a sonda, para o vdev e exclui o peer em seguida; não mantém associação sem EAPOL e chaves. Registra somente estágios, status e presença de AID. Build e assinatura passaram. A instalação expirou durante `Query-remove`; associação ainda não testada em hardware.

**v0.100.58–0.100.59 — transição PnP e scan:** envio de gerenciamento no canal do vdev, fechamento WDI enfileirado, chave de métricas aberta antes do fechamento e cancelamento de scan correlacionado pela transação WDI e ID do scan. Ambos os pacotes compilaram e foram assinados. A v0.100.59 entrou no Driver Store, com teste físico pendente. A parada administrativa do WLAN AutoConfig, tentada com a Wi-Fi desconectada durante o travamento PnP, permaneceu pendente. Não foi confirmada uma causa para a falha de remoção.

**v0.100.57 — teste após desligamento completo:** PCIe voltou e PnP código 0; a versão do binário configurado correspondia à v0.100.57. WLAN AutoConfig voltou a executar. `WlanScan` aceitou o pedido, mas a notificação ACM final retornou `NDIS_STATUS_REQUEST_ABORTED`. Rádio hardware e software ativados, zero redes no cache e nenhuma tentativa de associação. A reenumeração restaurou a interface e conservou o pacote selecionado na tentativa de atualização anterior.

**v0.100.60 — contrato WDI de scan:** o WDK 19041 define resultado imediato `WDI_SCAN_RESULTS` somente com `WDI_MESSAGE_HEADER`; o driver agora aceita esse tamanho de buffer e retorna o cabeçalho, além de mapear cancelamento para `NDIS_STATUS_REQUEST_ABORTED`. Build, assinatura e Inf2Cat passaram. A diferença do esquema é observada; a causa do abort na v0.100.57 ainda precisa de teste em hardware.

**v0.100.59–0.100.60 — atualização:** o PnP da v0.100.59 expirou em 242 s com `0xCFFFFFFF`. A v0.100.60 foi adicionada ao Driver Store. A seleção pelo SetupAPI com flags de reinício posterior registrou erro de acesso em uma etapa, mas o Windows passou a reportar a v0.100.60 e o caminho da imagem do serviço aponta para um binário com o mesmo hash do pacote. A conclusão da operação e o carregamento no kernel ainda precisam de confirmação. Os 26 testes offline passaram.

**v0.100.60 — teste após corte de alimentação:** o Windows carregou o pacote, PnP código 0, WLAN em execução, abertura etapa 6 e QMI 28/28. `WlanScan` retornou zero na solicitação, mas a notificação ACM de falha retornou `0xC001000C`. Cache WLAN com zero redes; associação e tráfego não foram exercitados. O ajuste de tamanho da resposta, sozinho, não resolveu a falha.

**v0.100.61 — reset STA:** a métrica de OIDs disponível apontou `OID_WDI_TASK_DOT11_RESET` como primeira rejeição. O novo handler valida os TLVs de reset e MAC, enfileira o ciclo WMI de excluir/recriar o vdev e emite conclusão WDI com o ID da transação. Build, assinatura, Inf2Cat e adição ao Driver Store passaram. Ainda é hipótese que resolver o OID afete o aborto do scan. A inspeção de `WdiWiFi.sys` confirmou que `CScanJob::OnJobStarted` também pode gerar `0xC001000C` antes de enviar um scan se o job já estiver cancelado; o ponto efetivo precisa de evidência do miniport.

**v0.100.60 — reinício do adaptador:** `pnputil /restart-device` continuou pendente por 269 s e o processo de teste foi encerrado. A métrica de fechamento permaneceu idêntica à anterior. A v0.100.61 está apenas no Driver Store; os 26 testes offline passaram e o Windows carregava a v0.100.60 nesta medição.

**v0.100.61 — seleção:** a atualização a quente expirou em 242 s com `0xCFFFFFFF`. A seleção pelo SetupAPI para o próximo boot registrou `0x00000005` numa etapa, mas a propriedade do dispositivo passou a 0.100.61.0 e o caminho da imagem do serviço correspondeu ao SHA-256 do pacote. Encerrei o utilitário que continuava pendente e reconfirmei a seleção. WLAN AutoConfig permaneceu em execução. Carregamento e scan seguem pendentes após desligamento completo.

**v0.100.61 — boot após desligamento completo:** WLAN AutoConfig em execução e boot tipo 0. NCM865 ausente no PCIe, apenas instância histórica em código 45. A última chegada registrada antecede o boot atual. Porta downstream presente e sem filhos ativos. Rescan PnP, reinício da porta dedicada e novo rescan retornaram 0, sem reenumerar a placa. A seleção do pacote e o hash do serviço ficaram corretos; reset WDI, scan e associação não foram exercitados.

**v0.100.61 — reaparecimento após UEFI Off → Auto:** dispositivo PCIe presente com v0.100.61 e Código 10 (`0xC0000001`). WLAN AutoConfig em execução. Métrica disponível etapa 6 e QMI 28/28; fechamento/OID podem ser anteriores. Build, assinatura, Inf2Cat e parser do coletor da v0.100.62 foram preparados para distinguir chegada, rejeição e conclusão de `OID_WDI_TASK_DOT11_RESET` com métricas escalares.

**v0.100.61 — nova medição elevada:** o pacote já estava associado (instalador 259), reinício PnP 0, código 10 após abertura e reativação. Limpeza anterior das métricas comprovou ausência de registros novos de abertura, fechamento e OID. BHI acessível, versão 2.0 e `EXECENV=2` (AMSS), enquanto o gate de abertura exigia `EXECENV=0`. A falha dessa execução precedeu o tratamento de reset STA.

**v0.100.62 — recuperação de AMSS na abertura:** quando a abertura encontra BHI 2.0 e AMSS, usa um proprietário temporário sem buffers DMA e o reset já validado para exigir PBL/MHI quiescente antes de iniciar uma nova sessão. Registra estado inicial e resultado da recuperação, além das métricas de solicitação e conclusão do reset WDI. Build, assinatura e Inf2Cat passaram. Teste físico iniciado.

**v0.100.62 — instalação física:** SetupAPI concluiu a associação do pacote e foi observada uma interface WLAN desconectada com PnP código 0. O coletor limpou as métricas do primeiro carregamento antes de solicitar reinício, então não há confirmação de qual ramo da abertura foi exercitado. `WlanScan` foi aceito, mas retornou `0xC001000C` e zero redes enquanto o reinício PnP estava pendente.

**v0.100.62 — após o teste de reinício:** o comando continuava pendente após 271 s. Encerrei o coletor e o utilitário PnP identificados pela árvore de processos; não restou processo de teste ativo. O dispositivo conservou Código 0, WLAN AutoConfig em execução e Wi‑Fi desconectado. Um novo `WlanScan` retornou novamente `0xC001000C` e zero redes. O estado do pedido interno de PnP e a origem do cancelamento da varredura permanecem indeterminados.

**Auditoria do plano:** a v0.100.62 foi reconfirmada no Windows 10 com a NCM865 presente e Código 0. Marquei detecção e ativação. A varredura teve sucesso na v0.100.56, mas ficou aberta pela regressão nas versões atuais. Associação e internet seguem abertas. Como o repositório Git começa em `win10`, mantenho uma cópia versionada de `PLAN.md` ali, sincronizada com a raiz do workspace.

**Baseline auditada:** build WDK, 26 testes C e dois testes Python passaram. O INF original na raiz declara build 22000 como piso; o trabalho permanece no miniport WDI para o Windows 10.

**v0.100.63 — rastreio da varredura:** provedor ETW registra retorno do OID, rejeições, publicação CE3, eventos de firmware, conclusão WDI e cancelamento. Os eventos carregam só dois escalares de status/detalhe, sem conteúdo dos quadros. Build, assinatura, Inf2Cat e 28 testes passaram. O leitor `tools/read-scan-trace.c` compilou com `cl /W4 /WX tools\read-scan-trace.c advapi32.lib` e decodificou um evento ETW de referência. Atualização física iniciada; a varredura continua aberta no plano.

**v0.100.63 — seleção e comparação com o host:** a atualização a quente expirou em 243 s. A seleção para o próximo boot reportou 0.100.63.0 e o SHA-256 da imagem do serviço igualou o pacote. O leitor, compilado também com `ole32.lib wlanapi.lib`, passou na amostra ETW de referência e no teste em tempo real com a v0.100.62 carregada: o host iniciou a varredura e concluiu com `0xC001000C`, sem redes. O leitor descarta eventos de outros adaptadores e não grava o rastreio do Windows em disco. O primeiro teste após o boot evita reinício do adaptador e coleta o resultado antes de outra troca de driver.

**v0.100.63 — reinício e enumeração:** a coleta automática confirmou ausência de interface WLAN e de instância PCIe presente. A instância histórica reportou `CM_PROB_PHANTOM`. A porta downstream dedicada, sem outros dispositivos cadastrados, aceitou desativação, reativação e nova detecção PnP e voltou ao estado OK. A NCM865 continuou ausente. A leitura WMI da MSI devolveu o mesmo sucesso genérico para nomes diferentes, sem confirmar o valor de Wi-Fi/BT. A configuração de firmware foi preservada.

**v0.100.64 — eventos WMI da varredura:** a v0.100.63 emitia o evento ETW de firmware durante a sonda de abertura. A v0.100.64 emite na tarefa WDI ativa, identifica endpoint, solicitante, scan e vdev e preserva o primeiro resultado terminal do firmware. A sonda e a tarefa usam o mesmo parser, que verifica os limites HTC, do trailer e do TLV. Build, assinatura, Inf2Cat, validade do catálogo e 28 testes passaram. O pacote foi adicionado ao repositório de drivers e o teste físico depende da reenumeração da NCM865.

**v0.100.65 — pausa do miniport:** o dump do reinício confirmou `DRIVER_POWER_STATE_FAILURE` (`0x9F`, parâmetro 1 igual a 4). Após 300 s, o thread que retinha o lock PnP ainda estava esperando a pausa do miniport no NDIS. O TAL retornava sucesso para parada RX, mas sua operação de descarte de fila vazia não chamava `RxFlushConfirm`, exigido pelo WDI. Adicionei a confirmação com o handle do datapath e um teste que cobre parada, descarte, remoção e ausência da função no contrato. Build, assinatura, Inf2Cat, validade do catálogo e 29 testes passaram. A correção da pausa ainda requer teste físico. A tentativa de suspensão teve reinício inesperado durante a transição e a coleta agendada não rodou. Evitei repetir a suspensão. A NCM865 apareceu depois com a v0.100.63 e Código 0. Uma varredura dessa versão ainda retornou `0xC001000C`, com zero redes e sem eventos de scan do miniport na coleta.

**v0.100.63 — rastreio da fila de varredura:** com os rádios de hardware e software ativos, reiniciar o WLAN AutoConfig manteve a falha. O rastreio WPP em memória do `WdiWiFi.sys` local registrou que o trabalho pai enfileirou o filho, expirou e pediu o cancelamento. O filho concluiu sem registrar entrada na rotina de início. Nenhum OID de scan chegou ao miniport nessa coleta. O leitor aceita `--host-wpp` para imprimir apenas os IDs e estágios conhecidos do formato identificado pelo PDB. Os eventos WPP desse formato não são vinculados ao GUID da interface. A v0.100.65 foi preparada por `DiInstallDriverW(DIIRFLAG_INSTALL_AS_SET)` com retorno de sucesso para evitar nova remoção a quente da v0.100.63.

**v0.100.65 — seleção com o dispositivo ausente:** o reinício voltou com `0x9F`, parâmetro 1 igual a 4. Desta vez o thread retinha o lock PnP em `RasPppoeCleanup`, durante a espera do NDIS por alterações de vínculo. A instância histórica ainda apontava para a v0.100.63. Com Código 45, selecionei o pacote assinado v0.100.65 pelo SetupAPI, filtrando a instância e a versão. A seleção retornou sucesso em menos de dois segundos, a propriedade da instância passou para 0.100.65.0 e o SHA-256 do serviço igualou o pacote. A nova detecção PnP continuou sem NCM865 presente. Isso separa a seleção do pacote da carga física do miniport.

**v0.100.66 — configuração do peer:** a sonda de conexão extrai capacidades e a interseção de taxas legadas da resposta 802.11, valida os limites dos IEs e rejeita taxas básicas que a STA não anunciou. Após uma associação 802.11 bem-sucedida, prepara `WMI_PEER_ASSOC_CMDID` e exige a confirmação do vdev e do peer antes de avançar o estágio. A sonda encerra o vdev e remove o peer. A conexão persistente ainda exige VDEV_UP, EAPOL, instalação de chaves e TAL TX/RX. Build, pacote assinado e 29 testes passaram. A v0.100.65 segue selecionada para isolar o teste físico da pausa e da varredura.

**v0.100.67 — identidade dos buffers RX:** o proprietário do boot mantém os registros RX em memória do host, fora do arena comum de DMA. A preparação confere cookie, endereço DMA e identidade SPT de cada slot, sem dereferenciar o endereço convertido retornado pelo hardware. O teste cobre também a resolução sem conversão, endereço divergente, cookie de outra página e slot fora do lote. Build, pacote assinado e 29 testes passaram. O consumo e a devolução dos buffers a partir das conclusões REO ainda precisam ser ligados ao TAL.

**Validação física da v0.100.65:** a coleta de partida encerrou sem instância PCIe presente. A coleta seguinte roda a cada dois minutos por até três horas e só solicita scan se a NCM865 reaparecer. A seleção e o pacote no serviço continuam validados por versão e hash. Preservo a instalação da v0.100.65 até testar a correção de pausa, assim as alterações posteriores de associação e RX podem ser isoladas.

**v0.100.68 — seleção de BSS WPA2:** a tarefa de conexão aceita candidato com beacon ou probe response e valida subtipo, transmissor e BSSID. A seleção respeita listas WDI de BSSIDs permitidos e proibidos e exige ERP quando o host restringe a PHY. Os testes cobrem wildcard, exclusão explícita, lista de PHY incompatível, quadro truncado e transmissor divergente. Build, pacote assinado e 29 testes passaram. A v0.100.68 permanece fora do repositório de drivers enquanto a v0.100.65 aguarda a validação em hardware.

**v0.100.69 — rejeição de associação:** quando o AP devolve um código explícito de rejeição de autenticação ou associação, o miniport envia o resultado WDI com o código 802.11 antes de concluir a tarefa com a falha original. O BSSID fica em memória e é zerado depois da indicação. A função recusa códigos ausentes ou fora do formato 802.11 e a sonda continua encerrando o vdev. Build, assinatura, Inf2Cat e 29 testes passaram. A versão em preparação permanece separada da v0.100.65 selecionada no Windows.

**v0.100.70 — ciclo do vdev associado:** após a confirmação do peer, a sonda emite `WMI_VDEV_UP` com AID e BSSID negociados. Na limpeza emite `WMI_VDEV_DOWN` antes de parar o vdev e remover o peer. O estágio registra consumo CE3 do comando, que ainda precisa de validação funcional em firmware. Em caso de falha de transporte, o proprietário continua retendo o DMA até reset confirmado. Build, pacote assinado e 29 testes passaram. O TAL ainda precisa transportar EAPOL e dados para manter a conexão.

**v0.100.71 — ciclo de vida do buffer de comandos WMI:** o driver limpa o buffer temporário quando o consumidor CE3 confirma a transferência. Se o comando permanece em voo após um erro, a limpeza fica para a desmontagem com posse DMA confirmada. O comando de cancelamento de scan segue a mesma regra. Build, assinatura, Inf2Cat, validade do catálogo e 29 testes passaram. As chaves ainda precisam ser encaminhadas ao firmware.

**v0.100.72 — conclusões RX da associação:** a sonda amostra até 16 conclusões dos anéis REO produzidas durante a tentativa de associação, até o produtor confirmado. A leitura usa o mesmo mapa de memória da configuração dos anéis e valida a identidade do buffer e o comprimento de MSDUs de um único buffer. O ETW registra só contagens. A sonda observa os descritores e deixa a entrega ao TAL e a reciclagem para a integração de RX. Build, assinatura, Inf2Cat, leitor ETW e 29 testes passaram.

**v0.100.73 — filtro HTT do primeiro anel MAC:** antes da associação o worker envia a seleção RXDMA com os offsets WCN7850 e os filtros de dados unicast e multicast, dados nulos e BAR. O comando só segue quando a configuração anterior do anel foi consumida e o cursor CE4 coincide. A confirmação é do transporte CE4. Build, pacote assinado e 29 testes passaram. A seleção da v0.100.65 para validar pausa e scan permanece separada.

**v0.100.74 — identificação de EAPOL no RX:** a sonda só consulta o conteúdo do buffer depois de resolver o descritor REO contra a tabela do host. Confere o bit de conclusão, os indicadores de erro, o comprimento e o preenchimento WCN7850. Reconhece EAPOL em Ethernet II e Native Wi-Fi e registra apenas contagens. Build, assinatura, Inf2Cat, leitor ETW e 29 testes passaram. A entrega ao TAL continua pendente.

**Teste físico da v0.100.65:** após a seleção com Código 45, o serviço do miniport foi confirmado em estado `Stopped`. Uma nova tentativa de enumeração pode então começar por reinício normal com a v0.100.65 já selecionada e sem precisar pausar o miniport antigo. A coleta periódica permanece registrada para o retorno do dispositivo.

**v0.100.65 — varredura confirmada em hardware:** após reinício com o miniport antigo parado, a NCM865 enumerou no PCIe com Código 0. A coleta agendada e duas repetições explícitas registraram envio de OID ao miniport, conclusão WMI, indicação WDI e evento WLAN AutoConfig de sucesso. Cada execução retornou três redes. Marquei a varredura nas duas cópias do plano. A conexão e o acesso à internet seguem pendentes.

**v0.100.74–0.100.76 — ampliação de varredura:** a atualização a quente a partir da v0.100.65 confirmou a pausa do miniport. Com a v0.100.75 a varredura concluiu em 22 frequências e com a v0.100.76, em 38. A listagem exibia os nomes vazios.

**v0.100.77 — nomes de rede e primeiro teste de conexão:** a instalação a quente concluiu com código 0. A correção do formato do corpo dos beacons mostrou quatro redes com nome. A rede autorizada apareceu com WPA2-Personal e foi selecionada sem distinguir maiúsculas de minúsculas. O perfil manual foi criado pela API WLAN. A tentativa terminou no evento 8002, razão 163851, sem gateway e sem métrica de associação.

**v0.100.78 — observabilidade de conexão WDI:** separa falha de estrutura, seleção e política no diagnóstico do OID e registra o estágio de conclusão. Os eventos contêm apenas escalares. Build WDK, leitor ETW, assinatura, catálogo e 29 testes passaram.

**v0.100.79 — tamanho do comando WDI:** em hardware, a versão anterior chegou a candidatos utilizáveis no WPP, mas o Windows abortou ao tentar ajustar o tamanho do TLV de conexão. A capacidade de comunicação anuncia 8192 bytes e a entrada da tarefa aplica esse limite. O leitor ganhou captura WPP em tempo real no fluxo de conexão com perfil existente, emitindo apenas etapas e escalares. Build, assinatura, catálogo e 29 scripts passaram.

**v0.100.80 — metadados do candidato:** a v0.100.79 carregou com código PnP 0 e chegou ao OID de conexão, com rejeição `0x0002010f`. O WDK identifica `0x10f` como `WDI_TLV_BSS_SELECTION_PARAMETERS`. O parser interpreta os indicadores de preferência e falha recente sem alterar a ordem do host. Valida tamanho, unicidade e recusa transição solicitada pelo AP. Build, assinatura, catálogo e 29 scripts passaram.

**v0.100.81 — início do vdev:** a v0.100.80 selecionou o candidato de 2447 MHz e avançou até `WMI_VDEV_START`, que expirou antes da autenticação. O worker deixou a sessão operacional indisponível após a falha. A versão nova usa requestor zero, espera até três segundos, valida os limites HTC/TLV da resposta e informa se o comando expirou antes ou depois do consumo CE3. Build, leitor ETW, assinatura, catálogo e 29 scripts passaram.

**v0.100.81 — abertura no primeiro teste físico:** o pacote foi selecionado, mas o firmware repetiu o assert 2137 na negociação WLFW, QMI 4 enviados/3 recebidos antes de `MEM_READY`. Reinicializar o adaptador e desativá-lo e reativá-lo mantiveram o código PnP 10. A tentativa de associação ainda não chegou ao novo tratamento de `WMI_VDEV_START`.

**v0.100.81 após reinício:** a coleta de inicialização confirmou PnP 0, interface WLAN e conclusão WMI/WLAN da varredura. A métrica persistida passou da etapa 3 para a etapa 5 com status `0xC00000B5`, indicando sucesso no início do vdev e na autenticação antes do timeout na associação. Uma chamada posterior retornou 87 e não criou uma tentativa nova, pois o perfil manual estava ausente no escopo consultado.

**v0.100.82 — confirmações dos quadros de associação:** o ETW registra consumo CE3, conclusão de TX e resposta 802.11, com códigos escalares. Aceita o bit Retry na resposta de autenticação e associação sem afrouxar a validação dos endereços. Quando apenas a resposta pelo ar falta, o worker encerra o vdev e preserva a sessão se o transporte e a limpeza estiverem confirmados. Build, leitor ETW, assinatura, catálogo e 29 scripts passaram.

**v0.100.82 — associação 802.11 em hardware:** a instalação a quente manteve PnP 0. A tentativa confirmou o início do vdev, recebeu autenticação e associação com código 802.11 zero, recebeu AID e avançou até o `VDEV_UP`. O REO forneceu um quadro EAPOL válido. A sonda expirou na limpeza com `0xC00000B5`, sem completar a conexão WLAN. A associação e a internet seguem abertas no plano.

**v0.100.83 — cópia EAPOL e limpeza do vdev:** a sonda valida os endereços da estação e do AP, verifica o tamanho EAPOL e preserva o quadro Native Wi-Fi ou converte Ethernet II em 802.11 com LLC/SNAP. A cópia de diagnóstico é apagada antes do retorno. O ETW registra a contagem e os códigos de `VDEV_DOWN`, `VDEV_STOP` e `PEER_DELETE`. Build, leitor ETW, assinatura, catálogo e 29 scripts passaram.

**v0.100.84 — recepção de controle HTT:** a v0.100.83 confirmou a conversão de um EAPOL físico. O timeout de limpeza ocorreu em `PEER_DELETE`, após `VDEV_DOWN` e `VDEV_STOP` com status zero. A versão nova adota os cursores iniciais CE1, recicla os 30 buffers de controle HTT e conta eventos de mapeamento usando somente o tipo numérico. O parser de remoção aceita TLV estendido dentro do tamanho confirmado e continua conferindo vdev e endereço em memória. A espera de até três segundos segue o fluxo de remoção do ath12k. Build, leitor ETW, assinatura, catálogo e 29 scripts passaram. [ath12k v6.12](https://github.com/torvalds/linux/blob/v6.12/drivers/net/wireless/ath/ath12k/peer.c)

**v0.100.85 — identidade do peer:** a v0.100.84 repetiu duas associações 802.11, com eventos HTT map/unmap, EAPOL convertido e limpeza WMI completa. A varredura voltou a completar entre tentativas. A versão nova exige map correspondente ao candidato para concluir a criação, e o unmap do mesmo peer/vdev acompanhado da confirmação WMI para concluir a remoção. O ETW registra só se houve confirmação de map/unmap. Build, leitor ETW, assinatura, catálogo e 29 scripts passaram.

**v0.100.86 — primeira saída EAPOL pelo datapath:** a v0.100.85 associou duas vezes em hardware, com a correspondência de map/unmap HTT e a confirmação WMI de remoção. A sonda nova prepara um EAPOL-Start em Native Wi-Fi para o AP selecionado depois de receber EAPOL. Publica um descritor TCL e aguarda consumo e liberação correspondente na WBM antes de apagar a cópia DMA. O ETW contém status e motivos escalares. Build, leitor ETW, assinatura, catálogo e 29 scripts passaram. [ath12k TX v6.12](https://github.com/torvalds/linux/blob/v6.12/drivers/net/wireless/ath/ath12k/dp_tx.c)

**v0.100.87 — bancos TCL:** duas tentativas da v0.100.86 chegaram ao estágio de TX com associação física e EAPOL RX confirmados. A configuração retornou `0xC0000182` antes da publicação. A versão nova verifica os cursores e aceita um banco compatível ou disponível, preservando bancos com configuração desconhecida. Build, leitor ETW, assinatura, catálogo e 29 scripts passaram.

**v0.100.88 — cifra inicial do banco TCL:** a v0.100.87 observou cursores zero e `0x38` nos sete bancos em duas tentativas. O valor coincide com `HAL_ENCRYPT_TYPE_OPEN` no campo de cifra da configuração do banco. A v0.100.88 reconhece esse estado inicial e mantém o campo ao programar Native Wi-Fi para testar EAPOL. Build, assinatura, catálogo e 29 scripts passaram.

**v0.100.88 — envio EAPOL confirmado pelo firmware:** duas tentativas receberam um EAPOL em REO e publicaram um EAPOL-Start no TCL. Em ambas, WBM devolveu a DMA correta, com fonte firmware (3) e resultado HTT OK (0). Os cursores avançaram e a limpeza WMI/HTT permitiu repetir a varredura. A versão ainda classificava somente o caminho TQM como êxito. O perfil Windows permaneceu desconectado porque o TAL ainda precisa conduzir a troca WPA2. [ath12k TX v6.12](https://github.com/torvalds/linux/blob/v6.12/drivers/net/wireless/ath/ath12k/dp_tx.c)

**v0.100.89 — preparação da recepção:** TAL prepara e libera um NBL com metadados WDI para o EAPOL recebido. WBM aceita a confirmação de firmware e preserva a verificação TQM. Build, leitor, pacote assinado e 29 testes passaram.

**v0.100.90 — comprimento do NET_BUFFER:** a v0.100.89 confirmou em hardware dois envios EAPOL com liberação WBM e reproduziu `NDIS_STATUS_RESOURCES` na preparação da recepção. O novo build confere o MDL e informa o comprimento útil antes de pedir o ponteiro a NDIS. Separa falhas de armazenamento e metadados. Build, pacote assinado e 29 testes passaram.

**v0.100.90 — abertura em hardware:** a instalação selecionou a versão, mas voltou a falhar em WLFW, com QMI 4/3 e assert 2137. A reinicialização PnP reproduziu Código 10. A preparação do NBL revisado aguarda recuperação da abertura.

**v0.100.91 — armazenamento do NBL:** o reinício recuperou a v0.100.90 e a varredura. A associação física voltou a passar, mas a checagem do MDL rejeitou o tamanho útil da recepção. A nova versão fornece memória não paginável, MDL e comprimento úteis a `NdisAllocateNetBufferAndNetBufferList` e libera os recursos na ordem inversa. O transporte de EAPOL usa a mesma rotina TCL para quadros preparados na memória do host. Build, pacote assinado e 29 testes passaram.

**v0.100.92 — indicação de recepção TAL:** a v0.100.91 preparou o NBL em dois ciclos físicos e manteve TX e limpeza. Agora a sonda publica um NBL por indicação em nível passivo. O TAL mantém a memória até o WDI devolver o NBL, ou a descarta se a indicação não recolher o quadro. A fila é protegida no stop, flush e resume. Build, leitor ETW, pacote assinado e 29 testes passaram. [Contrato de recepção WDI](https://learn.microsoft.com/en-us/windows-hardware/drivers/ddi/dot11wdi/nc-dot11wdi-ndis_wdi_rx_inorder_data_ind)

**v0.100.93 — peer no TAL:** a v0.100.92 confirmou duas indicações RX à pilha WDI com status zero em hardware. A nova versão registra o peer selecionado na porta STA para classificar a recepção. A exclusão assíncrona bloqueia a reutilização do identificador até confirmação, inclusive se a espera da sonda expirar. Testes cobrem exclusão síncrona e confirmação assíncrona. Build, pacote assinado e 29 testes passaram. [Contrato de criação de peer WDI](https://learn.microsoft.com/en-us/windows-hardware/drivers/ddi/dot11wdi/nc-dot11wdi-ndis_wdi_peer_create_ind)

**v0.100.94 — associação física no WDI:** a versão anterior recebeu `NDIS_STATUS_PAUSED` nas duas indicações para o peer. Após o registro do peer, a nova sonda indica `ASSOCIATION_RESULT` apenas para a associação 802.11 que chegou ao estágio operacional no firmware. O status de autorização continua zero e o resultado final da tarefa de sonda continua sendo falha porque o vdev é encerrado. Build, pacote assinado e 29 testes passaram. [Parâmetros do resultado de associação](https://learn.microsoft.com/en-us/windows-hardware/drivers/network/wdi-tlv-association-result-parameters)

**v0.100.95 — saída EAPOL do host:** a v0.100.94 confirmou em hardware a indicação RX do peer após o resultado de associação. A nova versão recolhe no máximo um EAPOL de TX na janela da sonda. O TAL retorna o NBL ao WDI, e o worker valida o quadro e usa o TCL/WBM para a saída. O mock confirma a ordem de transferência, conclusão e cancelamento. Build, leitor ETW, pacote assinado e 29 testes passaram. [Contrato de transmissão WDI](https://learn.microsoft.com/en-us/windows-hardware/drivers/network/wdi-tx-path)

**v0.100.96 — ciclo da estação no TAL:** a versão anterior aceitou RX em hardware, mas a janela de 250 ms não registrou TX de EAPOL do Windows. A nova sonda registra um único peer, atende CE2, IPCR, RX e TX em passagens durante 1250 ms e encerra o peer ao final. O mock cobre dois quadros RX no mesmo peer. Build, leitor, pacote assinado e 29 testes passaram.

**v0.100.97 — associação mantida para autenticação:** a v0.100.96 entregou dois EAPOL ao WDI no mesmo peer, com encerramento confirmado e sem resposta EAPOL do host. A nova versão mantém o recurso de firmware após concluir a associação física, com a porta controlada sem autorização, e atende EAPOL no worker. Conexão, desconexão, reset, exclusão de porta e timeout agora respeitam a estação ativa. Build, leitor ETW, pacote assinado e 29 testes passaram. [Contrato de desconexão WDI](https://learn.microsoft.com/en-us/windows-hardware/drivers/network/oid-wdi-task-disconnect)

**v0.100.98 — quadros na indicação de associação:** a v0.100.97 obteve `CONNECT_COMPLETE=0` e os eventos WLAN de associação e início de segurança. O host solicitou desconexão antes do TX EAPOL. A nova indicação carrega os corpos dos quadros validados, sem cabeçalhos MAC, e a instrumentação registra somente números de OID e status. As cópias são apagadas após uso. Build, leitor, pacote assinado e 29 testes passaram. [Indicação de resultado WDI](https://learn.microsoft.com/en-us/windows-hardware/drivers/network/wdi-tlv-association-result)

**v0.100.99 — políticas de recepção WDI:** a v0.100.98 registrou `0xE440001C` e `0xE4400024` com `NDIS_STATUS_NOT_SUPPORTED` durante o estabelecimento, mesmo com resultado de associação e EAPOL RX válidos. O driver agora valida as propriedades de privacidade e filtro dirigido e aplica a exceção apenas ao EAPOL unicast da estação associada. Os testes cobrem configuração vazia, tipos não suportados e limites dos TLVs. Build, leitor, assinatura, catálogo e 29 testes passaram. [Exceções de privacidade WDI](https://learn.microsoft.com/en-us/windows-hardware/drivers/network/oid-wdi-set-privacy-exemption-list)

**v0.100.99 — instalação:** o PnPUtil selecionou o pacote e retornou 3010. O dispositivo informou código 14. A coleta foi agendada para verificar enumeração e varredura após a próxima inicialização, sem registrar nomes de rede.

**v0.100.100 — filtro Native Wi-Fi:** a v0.100.99 carregou com Código 0 após o reinício e aceitou a exceção EAPOL. Durante a autenticação, uma máscara de oito bytes foi rejeitada antes da aceitação posterior do filtro somente dirigido. Foi adicionado o bit WDI de dados 802.11 ao caminho que já indica EAPOL em formato Native Wi-Fi da estação. Máscaras bem formadas e recusadas passam a ser registradas como escalares. Build, pacote assinado e 29 testes passaram.

**v0.100.101 — gerenciamento em broadcast:** a captura da v0.100.100 observou a máscara `0x0004000B`. O bit `WDI_PACKET_FILTER_802_11_BROADCAST_MGMT` agora ativa atualizações BSS a partir de beacons durante a associação. Os contadores da preparação e do agendamento de TX mostram se o sistema chegou ao TAL. Build, leitor, pacote assinado e 29 testes passaram.

**v0.100.101 — instalação:** o SetupAPI pediu reinício após a alteração do caminho do serviço. A versão selecionada permaneceu com Código 14 após `pnputil /restart-device`. A coleta de enumeração e varredura foi agendada para a próxima inicialização.

**v0.100.102 — agendamento do EAPOL:** a v0.100.101 carregou após o reinício, aceitou a máscara `0x0004000B` e aceitou três descritores de EAPOL, com zero chamadas de agendamento. O WDI cria os TIDs do peer com uma pausa inicial. O TAL agora libera apenas essa razão de pausa após criar o peer. A porta controlada continua restrita ao EAPOL validado. Build, assinatura, catálogo e 29 testes passaram. [Criação de peer WDI](https://learn.microsoft.com/en-us/windows-hardware/drivers/ddi/dot11wdi/nc-dot11wdi-ndis_wdi_peer_create_ind)

**v0.100.103 — instalação de CCMP:** na v0.100.102 o Windows enviou EAPOL através do TAL e solicitou a instalação das chaves após receber a resposta. A estação agora valida o pedido, confirma a instalação no firmware pelo evento WMI e conclui a OID pendente. A cópia de trabalho e o comando são apagados após uso. O contexto de chaves da sessão é apagado no encerramento. Build, leitor, assinatura, catálogo e 29 testes passaram. [Instalação WMI no ath12k v6.12](https://github.com/torvalds/linux/blob/v6.12/drivers/net/wireless/ath/ath12k/wmi.c)

**v0.100.103 — troca de pacote:** SetupAPI terminou a configuração do pacote com indicação de reinício e bloqueou em `Query-remove` da instância da v0.100.102. Uma consulta independente dos adaptadores também ficou pendente. A coleta automática após inicialização verifica enumeração, versão e varredura.

**v0.100.103 — diagnóstico após reinício:** a coleta e a consulta PnP confirmaram ausência física. A referência à versão selecionada veio da instância histórica. O dump registrou `DRIVER_POWER_STATE_FAILURE (0x9F)`, subtipo 4, após 300 s, com a thread de remoção em `ndis!ndisFInvokePause`. O dump não identificou a causa da espera. A nova detecção PCIe e o reinício da ponte dedicada não recuperaram o endpoint.

**v0.100.104 — sincronização de chave e envio:** o worker prioriza pedidos de chave CCMP do Windows e adia a última resposta WPA2 até o firmware confirmar a chave par a par. O TAL mantém o quadro pendente até envio ou cancelamento. Após conclusão do envio, o worker aguarda o consumo do comando de autorização do peer antes de retirar o prazo de associação. O leitor ETW registra o status sem material de chave. Build WDK, leitor ETW, assinatura, catálogo e os 29 testes passaram. A versão aguarda teste físico. Conexão e internet pela NCM865 continuam pendentes.

**v0.100.105 — reciclagem RX:** o worker mantém o consumidor REO entre associações, valida endereço, cookie e consumo no refill antes de reutilizar o buffer, e publica o novo produtor após confirmar a liberação no REO. A entrega ao TAL continua restrita a EAPOL da associação corrente. O teste offline cobre três voltas do refill, recusa de cauda fora da faixa publicada, tentativa de repostagem duplicada e descritores de enlace. Build WDK, assinatura, catálogo e 29 testes passaram. A consulta por ID PCI não encontrou endpoint presente. Sem prova de DMA, autenticação ou tráfego IP em hardware.

**v0.100.106 — recepção de dados protegidos:** o worker só entrega dados após a autorização do peer e a validação de decifragem, origem, chave e contador de repetição da associação. A indicação conserva o formato 802.11 exigido pelo WDI e aplica o filtro de destino. O multicast seletivo depende de uma lista de endereços ainda não implementada. Os testes offline cobrem a reconstrução de um quadro sintético e a recusa de conteúdo truncado, resultado de decifragem incompatível, transmissor incorreto e A-MSDU. Build WDK, assinatura, catálogo e 29 testes passaram. Sem validação de recepção CCMP em hardware.

**v0.100.107 — crédito da fila e diagnóstico PnP:** o dump da remoção da v0.100.102 mostrou o filtro Native WiFi em `Pausing`, com `nwifi!Dot11BlockSend` na pilha e `OID_DOT11_RESET_REQUEST` pendente no miniport. A extensão do depurador relatou zero NBLs rastreados e uma lista parcialmente ilegível. O TAL agora informa ao WDI quando o único crédito de envio está ocupado e o devolve após conclusão ou cancelamento. O teste cobre nova solicitação durante a devolução do NBL, espera pela chave e cancelamento durante a cópia. A hipótese de vínculo com o `0x9F` ainda depende de reprodução física. Build WDK, assinatura, catálogo e 29 testes passaram. [Contrato de fila WDI](https://learn.microsoft.com/en-us/windows-hardware/drivers/network/wdi-tx-path)

**v0.100.108 — envio de dados protegidos:** o TAL aceita dados comuns após autorização da estação e o worker exige a chave par a par confirmada. O caminho usa o banco CCMP, conserva a prioridade QoS e reutiliza o conjunto de cookies somente após concluir o envio anterior, com token novo por pacote. Os testes verificam rejeição de dados antes da autorização, de exceção de segurança após a autorização, de endereço incorreto, de QoS truncado e de TID inválido. Build WDK, assinatura, catálogo e 29 testes passaram. O pacote está disponível localmente. A validade da cifra no ar e o comportamento do firmware ainda dependem do retorno do endpoint PCIe.

**Validação pós-inicialização:** o leitor ETW também consulta o estado da interface pelo serviço WLAN, compara o SSID sem distinção de caixa e confirma WPA2-Personal/CCMP. O teste negativo com uma interface inexistente retornou insucesso sem expor identificadores. O coletor local verifica conexão e, quando há endereço e gateway IPv4, confirma a rota na interface e executa uma consulta DNS via HTTPS vinculada ao endereço da NCM865. A checagem imediata confirmou que o adaptador continua ausente, portanto a conexão e a prova de internet permaneceram pendentes. A tarefa local só roda na inicialização, usa o perfil já armazenado no Windows e não instala pacotes.

**v0.100.109 — multicast seletivo:** o miniport substitui a lista solicitada pelo Windows, respeita o limite anunciado de 32 endereços e a limpa após reset ou exclusão da porta. A validação offline cobre lista vazia implícita, truncamento, busca, capacidade e preservação da lista anterior diante de entrada inválida. O TLV `0x6A` foi confirmado na tabela do gerador de `WdiWiFi.sys` do Windows 10. Build WDK, assinatura, catálogo e 29 testes passaram. A inclusão no Driver Store retornou sucesso. A seleção diferida retornou `0xE0000217` enquanto a instância estava ausente e sem chave de classe do driver. O hash do binário registrado no serviço ainda corresponde à v0.100.103. [Contrato da lista multicast WDI](https://learn.microsoft.com/en-us/windows-hardware/drivers/network/oid-wdi-set-multicast-list)

**v0.100.110 — consulta de estatísticas e reinício:** após o reinício do Windows, o coletor de inicialização encerrou normalmente e confirmou a ausência física da NCM865. A ponte PCIe dedicada permaneceu presente e em estado OK. A OID `GET_STATISTICS`, observada nas tentativas WPA2 anteriores, agora informa conclusões de TX, recepções aceitas pelo TAL, recepções CCMP aceitas e repetições recusadas para o peer ativo. O TLV MAC `0xA6` de 110 bytes foi confirmado na tabela do parser local do Windows 10. A resposta sem peer ativo usa somente o cabeçalho e os contadores PHY permanecem sem instrumentação. Build WDK, assinatura, catálogo e 29 testes passaram. A inclusão no Driver Store retornou sucesso. Conexão e acesso à internet pela NCM865 ainda aguardam validação física. [Contrato das estatísticas WDI](https://learn.microsoft.com/en-us/windows-hardware/drivers/network/oid-wdi-get-statistics)

**Gatilho de reenumeração:** a tarefa local foi atualizada para conservar o gatilho de inicialização do Windows e também reagir ao evento Kernel-PnP 410 da NCM865. A inscrição encontra um evento histórico real da placa, e o Agendador confirmou os dois gatilhos. A inscrição específica ficou no Agendador local. A ausência atual impediu a execução pelo novo gatilho.

**v0.100.111 — exclusão assíncrona do peer:** na tentativa física com a v0.100.102, a remoção local do peer expirou depois de o firmware concluir a limpeza. O TAL agora encerra o fluxo local, mantém o identificador em exclusão e permite que o worker continue processando os comandos do Windows. A confirmação do WDI libera o identificador. Os testes cobrem confirmação durante o próprio callback, confirmação tardia, rejeição de outro identificador e recusa de RX e de associação enquanto a exclusão está pendente. Build WDK, assinatura, catálogo e 29 testes passaram. A inclusão no Driver Store retornou sucesso. A placa permanece ausente e o coletor continua preparado para a reenumeração. [Contrato de exclusão de peer WDI](https://learn.microsoft.com/en-us/windows-hardware/drivers/ddi/dot11wdi/nc-dot11wdi-ndis_wdi_peer_delete_ind)

**v0.100.112 — estado de porta durante reset:** os parâmetros de reset são validados antes de enfileirar a operação. Se houver troca de endereço, o worker preserva o endereço ativo enquanto encerra a estação no firmware e aplica o endereço novo na criação da estação seguinte. Ao concluir o reset, o driver limpa a lista multicast e restaura o filtro e a exceção EAPOL aos valores iniciais quando o Windows solicita os padrões. Os testes exercitam a solicitação com e sem endereço, dados truncados, endereço multicast e parâmetro desconhecido. Build WDK, assinatura, catálogo e 29 testes passaram. A inclusão no Driver Store retornou sucesso. O Windows continuou mostrando apenas a instância fantasma da placa. [Contrato de reset WDI](https://learn.microsoft.com/en-us/windows-hardware/drivers/network/oid-wdi-task-dot11-reset)

**v0.100.113 — retirada de chaves CCMP:** o miniport trata a solicitação de exclusão, verifica o peer e o índice e retira o estado local somente depois da confirmação do firmware. A exclusão da chave de grupo mantém a associação. A exclusão da chave par a par encerra a conexão para exigir nova autenticação. O teste offline cobre índices de grupo distintos, índices duplicados, dados truncados e o comando de firmware sem material de chave. Build WDK, assinatura, catálogo e 29 testes passaram. A inclusão no Driver Store retornou sucesso. A retirada e a renovação em hardware continuam sem validação. [Contrato de exclusão de chaves WDI](https://learn.microsoft.com/en-us/windows-hardware/drivers/network/oid-wdi-set-delete-cipher-keys)

**v0.100.114 — perda do peer no firmware:** o worker passa a acompanhar a remoção do peer da estação mesmo quando não existe um comando de remoção pendente. Um evento válido para o peer ativo encerra o vínculo e permite ao Windows tentar outra associação. Durante a limpeza, o worker reaproveita a confirmação de remoção já recebida e ainda aguarda a resposta WMI. O teste cobre ausência de vínculo, identificador diferente e evento duplicado. Build WDK, leitor ETW, assinatura, catálogo e 29 testes passaram. O coletor local recebeu o leitor atualizado. A inclusão no Driver Store retornou sucesso. Nenhum evento Kernel-PnP 410, 411 ou 420 do endpoint apareceu após o último boot. Sem teste físico da indicação de perda de conexão.

**v0.100.115 — sequência de autorização:** depois da confirmação da chave par a par, do término do envio da resposta final do Windows e do consumo do comando de autorização, o driver aguarda um eco WMI correlacionado à associação. O eco confirma que o processador WMI do firmware respondeu após o comando. A autorização da estação e a cifragem pelo rádio ainda precisam de comprovação física. O teste offline cobre eco de outra associação, endpoint diferente, trama truncada, TLV incorreto e trailer sobreposto. Build WDK, assinatura, catálogo e 29 testes passaram. Inclusão no Driver Store com sucesso. A coleta automática continua agendada para a reenumeração.

**Seleção do pacote e do perfil:** a enumeração de drivers compatíveis pelo PnPUtil apontou a v0.100.115 como melhor classificada. A instância histórica ainda não tem pacote vinculado, portanto a classificação é evidência de seleção prevista na próxima detecção. O leitor consulta os nomes dos perfis salvos na interface, prioriza o nome exato e usa correspondência sem distinção de caixa quando necessário. Build do leitor e 29 testes passaram. A tentativa com interface inexistente retornou código 87, sem iniciar conexão. O leitor atualizado foi conferido por hash no coletor e a tarefa mantém os gatilhos de boot e chegada PnP. [Consulta da lista de perfis WLAN](https://learn.microsoft.com/en-us/windows/win32/api/wlanapi/nf-wlanapi-wlangetprofilelist)

**Prova de internet por interface:** a sonda reutilizável `tools/confirm-interface-internet.ps1` aplica `IP_UNICAST_IF` e vincula o endereço de origem antes de abrir TLS com validação do certificado. A consulta DNS sobre HTTPS completou pela outra interface no teste de controle, e um índice inexistente retornou sem sucesso. A tarefa local verifica duas amostras e confirma o estado WPA2 da mesma interface depois de cada resposta. A execução imediata da tarefa confirmou ausência da placa, portanto nenhuma amostra contou como prova de internet pela NCM865. Os 29 testes do repositório passaram. [Opções IPv4 do Winsock](https://learn.microsoft.com/en-us/windows/win32/winsock/ipproto-ip-socket-options)

**Verificação da ponte dedicada:** o rescan PnP restrito à subárvore PCIe da NCM865 encerrou com código 0. A ponte permaneceu presente em estado OK e sem filhos. A função Bluetooth do WCN785x permanece enumerada separadamente por USB em estado OK. A lista de dispositivos presentes continua sem a função Wi‑Fi, embora a instância histórica exista. O resultado delimita o ponto em que o Windows fica sem o endpoint necessário para carregar o miniport, sem estabelecer a causa da perda do enlace. A tarefa de validação está pronta para a reenumeração. [Identificação da função USB do WCN785x](https://lists.openwall.net/linux-kernel/2024/11/21/783)

**v0.100.115 — teste após reenumeração:** a coleta automática registrou Código PnP 0 e redes visíveis. A conexão inicial reportou perfil ausente. O perfil foi restaurado no armazenamento WLAN, sem dados privados no repositório. Associação com status zero, duas confirmações de chaves CCMP do firmware e eventos WLAN 11005 e 8001 observados. O firmware completou o envio inicial de 153 bytes, mas descartou o de 131 bytes com código HTT 1. Não houve registro de autorização do firmware. A limpeza de peer e vdev retornou sucesso. O Windows ainda reportava a interface conectada após a limpeza, sem gateway IPv4 ou prova de internet.

**v0.100.116 — alternativa para a resposta final:** após descarte explícito pelo firmware e devolução do buffer, o driver tenta transmitir uma vez o mesmo quadro final fornecido pelo Windows usando o modo RAW. A separação entre autenticação e tráfego normal foi preservada. Build WDK, assinatura, catálogo e 29 testes passaram. [Códigos de conclusão do firmware WCN7850](https://github.com/torvalds/linux/blob/v6.12/drivers/net/wireless/ath/ath12k/hal_desc.h)

**v0.100.116 — troca em hardware:** SetupAPI concluiu a configuração da v0.100.116 e entrou em `Query-remove` após a desconexão solicitada ao Windows. O dispositivo ainda estava presente, a propriedade da instância apontava para a v0.100.116 e o hash do binário do serviço correspondia ao pacote. A atualização a quente ficou pendente. A parada do serviço WLAN também permaneceu pendente. O coletor está armado para comprovar a versão em execução após reiniciar.

**v0.100.117 — conclusão de TX no TAL:** o reinício resultou em `0x9F`, subtipo 4, após 300 s. O filtro Native WiFi estava em `Pausing` dentro de `nwifi!Dot11BlockSend`, com `OID_802_3_MULTICAST_LIST` pendente no filtro e `OID_DOT11_RESET_REQUEST` no miniport. O depurador não encontrou NBLs rastreados e relatou uma ligação ilegível. O driver anunciava a conclusão de todos os envios, mas dependia do sinalizador por quadro. O TAL agora cumpre a capacidade anunciada, incluindo cancelamentos depois de aceitar a transferência. O teste usa o sinalizador por quadro desligado nos caminhos de envio e cancelamento. Build, leitor, assinatura, catálogo e 29 testes passaram. A v0.100.117 foi adicionada ao Driver Store. O Wi‑Fi permaneceu ausente após o reinício, e o RAW da v0.100.116 ainda aguarda validação em hardware. [Contrato de capacidade de TX WDI](https://learn.microsoft.com/en-us/windows-hardware/drivers/network/wdi-tlv-datapath-capabilities)

**Coleta por instância PnP:** `tools/collect-ncm865-validation.ps1` usa a mesma instância para consultar presença, versão, interface WLAN e o índice da prova HTTPS. O perfil e o identificador específicos da máquina são passados exclusivamente pelo lançador local. O gatilho Kernel-PnP foi ampliado para os eventos 410 e 411, com correspondência validada contra o histórico do endpoint. A execução de controle informou `present=False`. Os 29 testes passaram. A próxima detecção poderá distinguir a placa ausente de uma tentativa de inicialização que falhou antes de criar a interface WLAN.

**Teste físico da v0.100.116 registrado pelo coletor:** a placa apareceu com código PnP 0, varredura e associação bem-sucedidas. O firmware confirmou as duas chaves CCMP e descartou a última resposta WPA2 nas tentativas Native Wi‑Fi e RAW, ambas com status HTT 1. O software WLAN temporariamente mostrou WPA2 conectado, sem IPv4, gateway ou acesso HTTPS pela interface. Na inicialização seguinte, o coletor confirmou novamente a ausência do endpoint PCIe. Não há prova de conexão estável ou internet.

**v0.100.118 — alternativa Ethernet II:** a versão substitui a tentativa RAW descartada em hardware por uma conversão restrita à última resposta WPA2. Os testes verificam endereço de destino e origem, EtherType, preservação do conteúdo e rejeição de quadros fora desse caso. Build WDK, assinatura, catálogo e 29 testes passaram. O pacote foi incluído no Driver Store. Com a instância fantasma verificada, a seleção usando o INF original do Driver Store retornou sucesso e o hash do binário registrado coincidiu com o pacote. A coleta de boot terminou sem placa presente, e a versão ainda não carregou em hardware. [Instalação diferida via SetupAPI](https://learn.microsoft.com/en-us/windows/win32/api/setupapi/nf-setupapi-setupdiinstalldevice)

**v0.100.119 — descritor estendido para EAPOL final:** a tentativa em hardware da v0.100.118 confirmou `HTT DROP` tanto para o descritor Native básico quanto para a conversão Ethernet II. O caminho atualizado espelha a sequência documentada para WCN7850: descritor MSDU estendido, override RAW, cifra aberta apenas para esta resposta WPA2, indicador de encaminhamento ao firmware e metadados HTT. O buffer da extensão permanece reservado até a conclusão WBM, e a autorização continua condicionada ao envio confirmado e à instalação CCMP. Build WDK e 29 testes passaram; pacote assinado e catálogo validados. A seleção e o teste em hardware ainda estão pendentes. Nenhum dado IP é liberado antes da autorização WPA2.

**v0.100.119 — seleção de hardware:** pacote assinado adicionado com sucesso ao Driver Store. A partir do INF armazenado pelo Windows, SetupAPI configurou a seleção diferida da v0.100.119 no endpoint físico, com propriedade de versão 0.100.119.0 e código PnP 0. É necessário desligar e iniciar o sistema para carregar o novo binário; a resposta WPA2 ainda não foi validada nessa versão.

**v0.100.119 — teste físico:** a versão carregou com PnP 0, encontrou a rede e completou a associação. O primeiro EAPOL teve conclusão HTT 0; a resposta final com extensão e metadados foi publicada, mas retornou HTT 1 (`DROP`). O firmware confirmou os pedidos CCMP e o vínculo foi encerrado. A indicação WLAN transitória de conexão não correspondeu a IPv4, gateway ou HTTPS pela interface. A causa do descarte permanece indeterminada.

**Descritor estendido — identificador físico:** removido o valor fixo do identificador de rádio nos metadados, que passa a ser derivado do identificador fornecido pelo firmware como no descritor básico. Build WDK e 29 testes passaram, incluindo identificadores distintos. A relação com a falha física permanece hipótese não demonstrada; teste em hardware pendente.

**v0.100.120 — ordem das chaves:** a referência ath12k registra que o firmware WCN7850 exige instalar a chave individual antes da chave de grupo. As capturas anteriores não identificam a classe de cada pedido. O ETW registra agora apenas a classe antes do comando WMI, sem dados de chave, para determinar a ordem efetiva. Build WDK, assinatura, catálogo e 29 testes passaram; a versão ainda não foi testada fisicamente. [Correção de ordem no ath12k](https://kernel.googlesource.com/pub/scm/linux/kernel/git/stable/stable-queue/+/de776402a935610925886ca0fa3315dbdacd4f74/releases/6.15.11/wifi-ath12k-install-pairwise-key-first.patch)

**v0.100.120 — seleção diferida:** o pacote foi adicionado ao Driver Store e selecionado via SetupAPI para o endpoint presente. A propriedade de versão retornou 0.100.120.0; o coletor de inicialização está armado. A propriedade de seleção não comprova que o binário já foi carregado.

**Retomada — dispositivo ausente:** a consulta PnP encontrou somente a instância fantasma e o serviço WLAN não apresentou interface sem fio. O coletor de validação registrou execução após a inicialização. Sem endpoint presente, não é possível testar a v0.100.120, comprovar conexão ou acesso à internet. Mantidos os itens pendentes do plano; o próximo passo é verificar e testar o driver carregado após a reenumeração, sem reinstalação presumida.


**Verifica??o de continuidade ? endpoint ausente:** a consulta aos dispositivos presentes n?o encontrou a fun??o Wi-Fi e o Windows informou nenhuma interface sem fio. Os 27 scripts `test-*.cmd` terminaram com c?digo 0. A tarefa de valida??o continua pronta, com gatilhos de boot e evento PnP e ?ltimo resultado 0. N?o h? evid?ncia nova para marcar conex?o ou acesso ? internet.


**Retomada — validação bloqueada:** a consulta de dispositivos presentes e de interfaces WLAN não encontrou a função Wi-Fi. Os 27 scripts `test-*.cmd` passaram novamente, sem comprovar associação nem internet. A tarefa `Ncm865ValidateWhenPresent` permanece pronta; testar a versão efetivamente carregada após a reenumeração, sem reinstalação presumida.

**Retomada — validação física indisponível:** a função Wi-Fi permanece ausente dos dispositivos presentes e não há interface WLAN. Os 27 scripts de teste passaram; a tarefa Ncm865ValidateWhenPresent permanece pronta e seu último resultado é 0. Conexão e internet continuam pendentes de teste físico após reenumeração, sem reinstalação presumida.

**Coleta antes do reinício manual:** a nova detecção na ponte PCIe teve saída 0 e a NCM865 continuou como instância histórica. O coletor registrou separadamente a versão selecionada 0.100.120.0. O teste com um identificador inexistente deixou os campos históricos vazios. A cópia local do coletor foi conferida e os 29 testes passaram. Após o reinício, verificar a presença do dispositivo e testar a versão carregada.

**v0.100.120 em hardware e preparação da v0.100.121:** PnP 0, varredura e associação confirmadas. O firmware confirmou a chave individual antes da resposta final, descartou a resposta e confirmou a chave de grupo depois. A interface ficou sem IPv4, gateway ou HTTPS. A v0.100.121 aguarda ambas as chaves antes de transmitir a resposta final e foi selecionada via SetupAPI. O efeito em hardware permanece por verificar. Build WDK, assinatura, catálogo e 29 testes passaram. Após o reinício, verificar a versão efetivamente carregada e testar a conexão antes de qualquer nova troca de pacote.

**v0.100.121 — verificação pós-reinício:** o Windows iniciou, a coleta registrou CM_PROB_PHANTOM e a versão selecionada 0.100.121.0. A nova detecção restrita à ponte PCIe retornou 0 sem recuperar a função Wi-Fi. Não houve teste WPA2 nem HTTPS nesta inicialização. O pacote e a coleta por chegada PnP permanecem preparados para quando o endpoint voltar.

**Diagnóstico de presença no barramento:** as coletas da v0.100.120 e da v0.100.121 registraram presença e ausência em inicializações consecutivas. Na inicialização sem Wi-Fi, a ponte PCIe continua presente e sem filhos e a função Bluetooth aparece em USB. O teste de varredura da ponte não recuperou o endpoint. Isso não exclui um estado de energia ou reset deixado pelo driver na sessão anterior. O controle indicado é uma série de reinícios e partidas a frio com ambiente independente, registrando o dispositivo no barramento antes de avaliar WLAN. Comparar com a UEFI atualizada para o modelo exato se a falha também ocorrer no controle. [Suporte oficial MSI](https://www.msi.com/Motherboard/MAG-X870E-TOMAHAWK-WIFI/support)

**Comparação de reset e detecção:** o detector local na Área de Trabalho registra presença PCIe, estado PnP, horário da consulta e início do Windows em um histórico cumulativo. A execução de controle registrou instância histórica e ausência física. Comparar a sequência e o resultado do reset no desligamento anterior com a detecção posterior, mantendo a versão e a configuração constantes, separando reinício de partida a frio e registrando sucessos e falhas. Um único sucesso não identifica qual caminho de reset é mais confiável.

**v0.100.122 — evidência de fechamento:** registro separado com horário UTC e etapas 1 (fechamento iniciado), 2 (caminho de reset iniciado), 3 (retorno do caminho de reset), 4 (recursos já sob posse do host), 5 (falha na espera pelo worker). Resultado e horário ficam disponíveis para o coletor, que também registra o horário do boot. Uma entrada antiga não comprova o fechamento da sessão anterior, e a primeira inicialização da v0.100.122 ainda não tem registro de fechamento dessa versão. O coletor atualizado passou em teste com registro sintético. Pacote selecionado via SetupAPI. No pós-reinício, confirmar a versão carregada e testar WPA2 e HTTPS antes de trocar o pacote.

**v0.100.122 após partida sem alimentação:** o endpoint voltou e a versão carregou. A primeira coleta parou com PSArgumentException ao consultar um valor de registro ainda inexistente. A correção obteve o valor como opcional e a tarefa repetida completou a varredura e o teste físico. O descarte ocorreu após as duas confirmações CCMP e o teste final registrou ausência de IPv4, gateway e HTTPS. Os 29 testes passaram. O próximo boot é um controle por reinício com a mesma versão: comparar a detecção com o registro temporal de fechamento e verificar/testar a versão carregada antes de nova troca.

**v0.100.123 — fechamento no desligamento do Windows:** com a v0.100.122 detectada após corte de energia, o reinício seguinte sem corte deixou apenas a instância histórica, sem registro de fechamento. O miniport não registrava ShutdownHandlerEx. A nova versão fecha a sessão em desligamento normal, espera o worker por até três segundos e retém os recursos se não puder confirmar a parada. O coletor diferencia fechamento WDI de desligamento do sistema. O pacote assinado foi selecionado na instância histórica e os 29 testes passaram. A seleção não demonstra chamada do callback nem detecção posterior ao reset. [Contrato do callback NDIS](https://learn.microsoft.com/en-us/windows-hardware/drivers/ddi/ndis/nc-ndis-miniport_shutdown)

**v0.100.123 — primeiro teste físico:** um reinício sem alimentação interrompida manteve a placa ausente. O corte de alimentação relatado pelo usuário recuperou o dispositivo. A v0.100.123 carregou com PnP 0, encontrou a rede e repetiu o descarte da última resposta após instalação individual e de grupo, sem IPv4 nem HTTPS. O reinício de controle seguinte sai de uma sessão física da v0.100.123 e pode, pela primeira vez, produzir a evidência do novo callback. Verificar o driver e testar a interface pós-reboot, comparando horário, etapa e status do fechamento anterior com a presença PCIe.

**v0.100.123 — primeiro reinício sem corte:** PnP 0 e pacote carregado novamente, confirmado pela coleta e pelo detector do usuário. Sem registro temporal de fechamento no coletor ou nas chaves consultadas. As métricas legadas mostram zero para worker, join e liberação, sem horário que permita atribuí-las ao boot anterior. O teste WPA2 continuou sem autorização e o teste IP continuou negativo. Repetir o controle com o mesmo pacote e verificar/testar o driver após o boot antes de trocar a versão.

**v0.100.124 — formato HTT coerente com a versão anunciada:** no segundo reinício sem corte com a v0.100.123, a NCM865 voltou com PnP 0, varreu e associou, mas o firmware voltou a descartar a resposta WPA2 final; não houve IPv4, gateway ou HTTPS. Sem registro de fechamento datado, a causa da melhora na detecção permanece indeterminada. A v0.100.124 inclui a opção de versão 2 na solicitação HTT e aplica o layout correspondente aos descritores básico e estendido, seguindo a implementação de referência. A relação com o descarte é hipótese. Build WDK, assinatura, catálogo e 29 testes passaram. Pacote selecionado via SetupAPI. Após o próximo boot, verificar e testar o driver carregado antes de qualquer nova troca. [Referência ath12k para WCN7850](https://lists.infradead.org/pipermail/ath12k/2025-February/005593.html)

**v0.100.124 — validação física e estado transitório:** o novo formato HTT preservou PnP 0, varredura e associação, mas não resolveu o descarte após as confirmações das chaves. O coletor passa a consultar novamente o estado WPA2 após o intervalo para obtenção de IPv4, antes da prova HTTPS. A execução direta confirmou diferença entre a indicação inicial e o estado desconectado ao fim da espera, sem IPv4 ou gateway. Os 29 testes passaram. Os itens de conexão e internet seguem pendentes.

**v0.100.125 — falha WPA2 com descarte confirmado:** o worker limpa o vínculo assim que o firmware descarta a resposta final e devolve o buffer. Em falhas sem devolução, preserva o caminho de retenção de DMA. A autorização retorna falha se o peer desaparecer. Build WDK, assinatura, catálogo e 29 testes passaram. Após o reinício, verificar a versão carregada e testar antes de nova instalação. [Formato e classes das chaves no ath12k](https://gbmc.googlesource.com/linux/+/fcc79e1714e8c2b8e216dc3149812edd37884eef/drivers/net/wireless/ath/ath12k/wmi.h)

**v0.100.126 — política de cifragem WDI:** a v0.100.125 confirmou em hardware a limpeza logo após HTT DROP e a ausência de conexão. O TAL preserva o campo ExemptionAction com o quadro retirado da fila e registra seu valor escalar para a resposta final. O teste TAL confere o repasse inclusive com exceção condicional. Build, assinatura, catálogo e 29 testes passaram. Após o reinício, verificar e testar o driver carregado, coletando a política efetivamente solicitada antes de decidir qualquer ajuste na cifragem. [Contrato de cifragem WDI](https://learn.microsoft.com/en-us/windows-hardware/drivers/ddi/dot11wdi/ne-dot11wdi-_wdi_exemption_action_type)

**v0.100.127 — Native Wi-Fi com a política observada:** a v0.100.126 capturou WDI_EXEMPT_ALWAYS na resposta final e voltou a receber HTT DROP. A referência usa o caminho RAW para compensar uma diferença quando o vdev está em modo Ethernet. Esta versão testa o caminho Native do vdev atual após confirmação da chave individual e da chave de grupo. Mantém a verificação de envio e a porta controlada. Build, assinatura, catálogo e 29 testes passaram. Após o reboot, verificar e testar o driver carregado antes de qualquer nova troca. [Referência ath12k](https://lists.infradead.org/pipermail/ath12k/2025-May/007087.html)

**v0.100.127 — validação física:** o Windows carregou a versão com PnP 0 e encontrou a rede. A associação 802.11 retornou sucesso. O firmware aceitou o primeiro EAPOL e confirmou PTK antes de GTK. O WDI pediu isenção de cifragem para a resposta final. O envio Native Wi-Fi recebeu HTT DROP, a limpeza concluiu e a interface permaneceu desconectada. Esses resultados ainda deixam a causa do descarte em aberto.

**v0.100.128 — identificação do peer no caminho de dados:** o descritor deixava zerados os campos de busca AST. O ath12k usa, para uma estação, o índice e o hash correspondentes ao ponto de acesso. O port passou a extrair os dois campos dos eventos HTT Peer Map 2 e 3, mantendo o formato legado, e usa os valores ao produzir os descritores. Os vetores cobrem as três variantes, truncamento e a codificação do índice e do conjunto de cache. Build WDK, assinatura, catálogo e 29 testes passaram. Windows confirmou a seleção diferida. Após o reinício, verificar e testar o driver carregado antes de instalar outro pacote. [Referência ath12k](https://github.com/torvalds/linux/blob/afb923b8198aa71e5b8e65268e598026faf43f12/drivers/net/wireless/ath/ath12k/peer.c)

**v0.100.129 — busca pelo índice do ponto de acesso:** a v0.100.128 preencheu os campos do descritor, mas o perfil da estação ainda não habilitava a busca pelo índice. A nova versão habilita a busca para mapas HTT com AST e mantém o comportamento anterior no mapa legado. A coleta passou a registrar o tipo do mapa e o valor do perfil de transmissão, sem mac, chaves ou índices individuais. Build WDK, assinatura, catálogo, análise sintática do coletor e 29 testes passaram. O Windows confirmou a seleção diferida. Após o reinício, verificar e testar o driver carregado antes de nova instalação. [Perfil de estação no ath12k](https://github.com/torvalds/linux/blob/afb923b8198aa71e5b8e65268e598026faf43f12/drivers/net/wireless/ath/ath12k/dp.c#L342-L354)

**v0.100.130 — ordem de conclusão do WPA2:** a v0.100.129 confirmou em hardware a busca AST ativa e repetiu o descarte da resposta final, sem IPv4 ou HTTPS pela placa. A v0.100.130 remove a espera artificial pelas chaves para a resposta final já disponibilizada pelo Windows e atende o envio pendente antes de solicitar a instalação inicial quando ambos chegam juntos. A confirmação de cada OID continua dependendo do firmware. A autorização ainda exige resposta final confirmada, as duas classes de chave instaladas e confirmação do firmware. O rastreio registra as classes instaladas no instante do envio, sem material de chave. A ordem que o Windows permitirá em hardware segue por verificar. Build WDK, assinatura, catálogo e 29 testes passaram. O pacote foi selecionado. Após reiniciar, verificar e testar o driver carregado antes de nova troca. [Ordem de referência do supplicant](https://android.googlesource.com/platform/external/wpa_supplicant_8/+/0be32f16ad21da5b5f30ab56b2b49a10260c41fc/src/rsn_supp/wpa.c)

**v0.100.131 — modo de encapsulamento explícito:** a v0.100.130 confirmou o descarte da resposta final sem PTK ou GTK instaladas. Versões anteriores registraram o mesmo descarte com ambas confirmadas. O caminho de transmissão do port já usa Native Wi-Fi no perfil TCL e agora solicita o mesmo modo ao firmware antes da associação, como na configuração de referência. O valor padrão anterior do firmware e sua relação com o descarte seguem indeterminados. Build WDK, assinatura, catálogo e 29 testes passaram. Windows confirmou a seleção diferida. Após o reinício, verificar e testar o driver carregado antes de nova instalação. [Configuração do vdev no ath12k](https://github.com/torvalds/linux/blob/afb923b8198aa71e5b8e65268e598026faf43f12/drivers/net/wireless/ath/ath12k/mac.c#L9783-L9812)

**v0.100.132 — contadores de classificação do firmware:** a v0.100.131 repetiu HTT DROP com Native Wi-Fi configurado e com zero classes de chave instaladas ao enviar a resposta final. A análise estática do original 3.1.0.1430 encontrou os rótulos dos contadores EAPOL em RVA 0x2d8390 e 0x2d85b0. A versão nova solicita TX DE antes da associação e após descarte confirmado, com prazo de 250 ms por consulta. Verifica o identificador da solicitação e os limites de cada TLV; registra somente os contadores de M4, AST inválido, falha de busca EAPOL e M4 duplicada. O firmware pode não oferecer esses contadores. Build WDK, assinatura, catálogo, leitor ETW e 29 testes passaram. Pacote selecionado para validação após reiniciar. [Formato de referência TX DE](https://git.zx2c4.com/linux-rng/diff/drivers/net/wireless/ath/ath12k/debugfs_htt_stats.h?id=9410645520e9b820069761f3450ef6661418e279)

**v0.100.133 — autorização inicial do peer:** a v0.100.132 confirmou que o firmware classificou a primeira resposta final publicada pelo driver como duplicada. O ath12k mantém o requisito de WPA2 e suprime WMI_PEER_AUTH na associação com criptografia de hardware. O port agora faz o mesmo, exigindo confirmação da resposta final e das duas classes de chave antes de solicitar autorização. A relação com a classificação de duplicidade permanece hipótese até o teste em hardware. Build WDK, assinatura, catálogo e 29 testes passaram. O Windows confirmou a seleção diferida. Após o reinício, verificar e testar o driver carregado antes de nova instalação. [Flags da associação no ath12k](https://github.com/torvalds/linux/blob/afb923b8198aa71e5b8e65268e598026faf43f12/drivers/net/wireless/ath/ath12k/wmi.c#L2062-L2072)

**v0.100.133 — conexão e internet validadas:** reinício normal com PnP 0 e versão 0.100.133.0. Varredura concluída e rede alvo encontrada. O firmware confirmou o último envio WPA2 e as duas instalações CCMP, e a autorização retornou sucesso. Após obter IPv4 e gateway, as duas sondas HTTPS com socket e origem vinculados à interface retornaram sucesso e confirmaram WPA2-CCMP após cada amostra. Os 29 testes passaram novamente. Os planos foram marcados. Verificar e testar esta mesma versão após o reinício de controle antes de declarar o encerramento.

**Encerramento da v0.100.133:** em 16/12/2026, a mesma versão reenumerou após um reinício normal de controle, com PnP 0 e miniport em execução correspondente ao binário do pacote assinado para teste. A rede foi encontrada e a autorização WPA2-CCMP voltou a concluir. A interface obteve IPv4 e gateway. Duas consultas DNS via HTTPS, com índice e IP de origem da NCM865, retornaram sucesso e o Windows confirmou WPA2-CCMP após cada consulta. Suíte integral repetida com 29 testes passando, e os cinco itens estão marcados nas duas cópias do plano.

**v0.100.134 — primeira etapa de desempenho:** a espera de cada transmissão pode ser arredondada para o próximo tick padrão, e a fila atual admite um quadro de saída de cada vez. A versão usa um temporizador de alta resolução para consultar conclusões de dados protegidos, processa até 64 entradas RX por passagem durante tráfego autorizado e usa espera curta durante atividade recente. O temporizador é de propriedade do worker e encerrado junto com ele. Mantém o caminho de autenticação. O modo de associação legado 802.11g continua sendo um limite separado para atingir 300 Mbps. Build WDK, assinatura, catálogo e 29 testes passaram; o efeito na velocidade aguarda o teste em hardware. O plano versionado foi sincronizado com o item novo e os marcadores de conclusão foram retirados enquanto a meta de desempenho estiver pendente. Após reiniciar, verificar e testar o driver carregado antes de instalar outra versão. [Temporizadores de alta resolução no Windows](https://learn.microsoft.com/en-us/windows-hardware/drivers/kernel/high-resolution-timers)

**v0.100.134 — medição pós-reinício:** PnP 0 e v0.100.134 carregada. Varredura, WPA2-CCMP e internet passaram. O mesmo ensaio HTTPS de 256 KiB e socket vinculado à NCM865 mediu 7,45 Mbps no download e 3,85 Mbps no upload. A abertura HTTPS com resposta vazia caiu de 397 para 186 ms nesse ensaio, que inclui TCP/TLS e não equivale à latência do Speedtest. As observações WLAN mostraram canal 8 e canal 128 para a rede alvo. Em 5 GHz o canal 128 é DFS. A associação atual é restrita a 2,4 GHz legado. A meta de 300 Mbps nas duas direções e todas as latências abaixo de 100 ms permanece aberta. [Referência de canais DFS](https://www.cisco.com/c/en/us/support/docs/smb/wireless/CB-Wireless-Mesh/kmgmt3539-dfs-channel-identification-cbw.html)

**v0.100.135 — negociação inicial de 802.11n:** em 2,4 GHz, a associação passa a oferecer HT20 e WMM diante de capacidades correspondentes do ponto de acesso e da política do Windows. A confirmação WMI usa os MCS da resposta, limitados a duas cadeias e a uma quando a política de economia espacial do peer exige cautela. O WDI recebe o PHY efetivamente negociado. Os testes cobrem o modo legado, a presença e o truncamento das capacidades HT/WMM e a serialização dos MCS e do PHY. Build WDK, assinatura, catálogo e 29 testes passaram. O pacote foi selecionado. Após reiniciar, verificar e testar o driver carregado antes de instalar outro. O limite de 300 Mbps ainda exige evoluir o modo de rádio e a fila de transmissão. [Modos PHY no WMI](https://android.git.googlesource.com/kernel/common/+/1798561befd8be1e52feb54f850efcab5a595f43/drivers/net/wireless/ath/ath12k/wmi.h) [Tipos PHY no WDI](https://learn.microsoft.com/en-us/windows-hardware/drivers/ddi/dot11wificxtypes/ne-dot11wificxtypes-wdi_phy_type)

**v0.100.136 — recepção Native Wi-Fi com QoS removido:** após associação 802.11n com a v0.100.135, houve IPv4 e gateway, mas HTTPS pela própria placa falhou. O código até então descartava a variante de um quadro QoS em que o firmware retira o campo QoS Control durante a decapsulação. O port agora reconstrói esse campo a partir do descritor da recepção, só aceita a forma encurtada quando o cabeçalho LLC/SNAP confere e mantém as verificações de decifragem, endereços e proteção contra repetição. A relação com a falha HTTPS ainda precisa de teste em hardware. Build WDK, assinatura, catálogo e 29 testes passaram. Windows confirmou a seleção, e o próximo passo é verificar e testar o driver carregado após o reinício. [Recepção Native Wi-Fi no ath12k](https://cos.googlesource.com/third_party/kernel/+/5e8c898c7467dc823ac777514f3056b390bbad06/drivers/net/wireless/ath/ath12k/dp_rx.c)

**v0.100.137 — despertar por tráfego pendente:** quando o TAL publica um quadro disponível, sinaliza um evento de sincronização de vida útil do adaptador. O worker pode acordar no momento da publicação durante a espera entre pacotes, inclusive enquanto usa o temporizador de alta resolução. A espera por conclusão DMA e a autenticação mantêm seus caminhos. Os testes confirmam que o evento só é sinalizado depois de publicar o quadro e não é sinalizado no cancelamento antes da transferência ao worker. Build WDK, assinatura, catálogo e 29 testes passaram. O pacote foi selecionado. Após o reinício, verificar e testar o driver carregado antes de qualquer instalação adicional. [Eventos de sincronização no Windows](https://learn.microsoft.com/en-us/windows-hardware/drivers/ddi/wdm/nf-wdm-kesetevent)

**v0.100.138 — priorizar indicações RX em lote:** a v0.100.137 manteve a conectividade e voltou a completar o upload de 256 KiB na repetição. A versão nova acumula até 64 quadros de dados já autorizados e entrega uma cadeia de NBLs ao WDI por passagem do worker. A autenticação mantém a entrega imediata. Os contadores contabilizam apenas lotes retirados pelo WDI com sucesso. A limpeza da estação e do TAL devolve quadros pendentes e suas referências. Os testes exercitam a indicação diferida e a limpeza antes da indicação. Build WDK, assinatura, catálogo e 29 testes passaram. O pacote foi selecionado. Após o reinício, verificar e testar o driver carregado antes de nova instalação. [Indicação de lotes ao WDI](https://learn.microsoft.com/en-us/windows-hardware/drivers/ddi/dot11wdi/nc-dot11wdi-ndis_wdi_rx_inorder_data_ind)

**v0.100.139 — reuso do mapeamento PCIe:** a recepção em lotes da v0.100.138 passou em hardware e a sonda de 1 MiB mostrou mais folga no download que no upload. A nova versão mapeia a janela de dados junto ao BAR0 na abertura da sessão e emprega o mesmo endereço virtual para TX e avanço do anel RX. A seleção e restauração do registrador de janela, as verificações de limites e remoção e a confirmação de DMA continuam no caminho de dados. Build WDK, assinatura, catálogo e 29 testes passaram. Windows confirmou a seleção. Após o reinício, verificar e testar o driver carregado antes de instalar outro. A serialização de TX e a negociação de um modo de rádio compatível com a meta ainda exigem trabalho.

**v0.100.140 — recepção durante a conclusão de TX:** o worker antes aguardava o retorno WBM sem consultar os anéis de recepção. A nova versão consulta eventos de peer e atende uma passagem RX enquanto espera por dados protegidos. A atividade RX bem-sucedida permite reconsultar o WBM imediatamente e o quadro DMA ainda só é liberado após a conclusão validada ou o reset confirmado. A autenticação segue com a espera anterior. Os resultados de 256 KiB e 1 MiB continuam sendo sondas curtas por interface e não demonstram a meta de 300 Mbps. Build WDK, assinatura, catálogo e 29 testes passaram. O Windows confirmou a seleção. Após o reinício, verificar e testar o driver carregado antes de nova instalação.

**v0.100.140 — reinício com ausência PCIe:** a sessão seguinte registrou Kernel-Power 41 com bugcheck 0x124, parâmetro 1 igual a 0x10. O registro WHEA associado contém referências a STORPORT, stornvme e NVMe, sem identificar a NCM865 como origem. O evento volmgr 161 registrou falha na gravação do dump, e não há dump novo disponível. O histórico PnP confirma apenas a seleção de 0.100.140.0. A ponte continua sem filhos após rescan. A carga da nova versão e seu desempenho seguem sem validação física. Foi mantido o mesmo pacote para um reinício normal de recuperação. Após o reinício, verificar e testar o driver carregado antes de qualquer troca. [Parâmetros do bugcheck 0x124](https://learn.microsoft.com/en-us/windows-hardware/drivers/debugger/bug-check-0x124---whea-uncorrectable-error)

**v0.100.141 — fila de transmissão do TAL:** o reinício de recuperação não reenumerou o endpoint. A nova fila recebe até oito quadros já autorizados por vez, preserva ordem, confirma cada ID ao WDI e permite devolver os créditos após uma passagem do worker. A conclusão de rádio ainda ocorre uma por vez no anel DMA desta versão. Os testes cobrem lotação, reutilização dos slots e cancelamento da fila, além do caminho de autenticação com um crédito. Build, assinatura, catálogo e 29 testes passaram. Mantida a v0.100.140 como pacote selecionado para obter uma medida em hardware antes de trocar a versão. [Créditos e conclusões TX no WDI](https://learn.microsoft.com/en-us/windows-hardware/drivers/network/wdi-tx-path)

**v0.100.142 — transmissão em lotes no hardware:** a fila introduzida na v0.100.141 pode publicar até oito quadros de dados autorizados em uma passagem, com buffers DMA independentes e conclusão individual. O worker continua atendendo a recepção enquanto espera pelas conclusões. Em caso de retorno inválido ou de tempo esgotado, os buffers ainda sob controle do dispositivo ficam reservados até o procedimento de limpeza do worker. Os testes cobrem o avanço circular dos cursores, seus limites e o retorno individual ao Windows. Build WDK, assinatura local, validação de catálogo e 29 testes passaram. O pacote de teste ficou em `build/test-0.100.142`. O Windows continua com a v0.100.140 selecionada. Não houve medição de velocidade ou latência nesta versão porque a NCM865 segue sem enumerar no PCIe. [Referência do driver ath12k para a conclusão de TX](https://android.googlesource.com/kernel/common/+/cbaac68987b8699397df29413b33bd51f5255255/drivers/net/wireless/ath/ath12k/dp_tx.c)

**Validação comparável de desempenho:** `tools/measure-ncm865-speedtest.ps1` vincula o teste ao IPv4 da NCM865, exige o ID do servidor e rejeita resultados com outra origem, outro servidor ou métricas faltantes. O cálculo compara Mbps e milissegundos antes de arredondar. O Ookla CLI 1.2.0.84 foi preparado em `%LOCALAPPDATA%/NCM865/OoklaCLI-1.2.0`, com verificação SHA-256 pelo manifesto WinGet e confirmação dos argumentos na ajuda do executável. Da raiz de `win10`, o comando é `& ./tools/measure-ncm865-speedtest.ps1 -ServerId 50336 -SpeedtestPath "$env:LOCALAPPDATA/NCM865/OoklaCLI-1.2.0/speedtest.exe"`. O ID 50336 é listado para Life Tecnologia, em Marília. O registro original identifica o servidor pelo nome e cidade, sem ID numérico, portanto a correspondência exata com a referência anterior ainda não foi confirmada. Validado o bloqueio sem a placa e seis cenários simulados, incluindo valores de fronteira, latência ausente, IP divergente e servidor divergente. Os 29 testes do repositório passaram. [Manual da CLI](https://www.gsp.com/cgi-bin/man.cgi?topic=speedtest) · [Lista de servidores](https://linuxspeedtest.com/servers/brazil/)

**v0.100.140 — teste físico e seleção da v0.100.142:** a placa voltou após um novo boot, com PnP 0 e v0.100.140 carregada. Passaram varredura, associação 802.11n com WPA2-CCMP e duas consultas HTTPS pela própria placa. A sonda de 256 KiB mostrou variação, com 0,82/0,16 Mbps e 8.804 ms para abrir uma resposta vazia. A de 1 MiB mediu 17,60/5,68 Mbps e a abertura levou 173 ms. As duas incluem TCP/TLS. A CLI Ookla exigiu aceite antes de iniciar e não produziu medição comparável. Em seguida, o Windows confirmou a seleção diferida da v0.100.142. Após o reinício, verificar e testar o driver carregado antes de qualquer nova instalação.

**v0.100.142 — validação após reinício:** a NCM865 reapareceu com PnP 0 e a versão selecionada carregou. A reconexão explícita pelo perfil salvo passou após a varredura inicial. O Windows confirmou WPA2-CCMP e 802.11n no canal 8, com IPv4, gateway e duas consultas HTTPS vinculadas à interface. As sondas HTTPS mediram 0,44/13,10 Mbps em 256 KiB, 18,41/27,31 e 30,97/26,80 Mbps em 1 MiB e 11,70/34,66 e 2,49/34,66 Mbps em 4 MiB. A abertura da resposta vazia nas duas rodadas de 4 MiB levou 154 e 152 ms, incluindo TCP/TLS. A associação permaneceu ativa ao fim. Na mesma sonda de 1 MiB, a v0.100.140 havia medido 17,60/5,68 Mbps. Os resultados mostram melhora de upload nessas amostras e variabilidade no download. A taxa de enlace exibida pelo Windows excedeu o que 802.11n pode fornecer e foi descartada como indicador de negociação. A v0.100.142 permanece selecionada. O código de conexão ainda limita a associação a 2,4 GHz e HT20, portanto um modo de rádio de maior largura de banda continua necessário para a meta de 300 Mbps. Não houve medição comparável das três latências do Speedtest.

**v0.100.143 — identificação de VHT80 na varredura:** o parser cruza a frequência primária reportada pelo firmware com o bloco anunciado pelo ponto de acesso e coleta os mapas de MCS de transmissão e recepção. Dados VHT ausentes, duplicados ou inconsistentes deixam o BSS visível sem classificá-lo como VHT80. O evento ETW `scan-vht80` registra apenas as frequências primária e central. Esta etapa não habilita transmissão em 5 GHz nem altera as regras de DFS. Os testes cobrem VHT80, segundo segmento, primária fora do bloco, frequência divergente, primeiro fluxo indisponível e elementos duplicados. Build WDK, leitor ETW, catálogo assinado e 29 testes passaram. O pacote de teste `build/test-0.100.143` ficou disponível localmente, com a v0.100.142 ativa. [Estruturas VHT do Linux](https://kernel.googlesource.com/pub/scm/linux/kernel/git/shuah/linux-kselftest/+/master/include/linux/ieee80211-vht.h)

**v0.100.144 — política de canal para VHT80:** o diagnóstico exige uma regra do firmware que cubra os 80 MHz completos, verifica os limites da banda de 5 GHz e considera restrições nas regras sobrepostas. O evento `scan-vht80` conserva a frequência primária no primeiro campo. No segundo, os 16 bits baixos representam a frequência central em MHz e os altos identificam a classificação: 0 indisponível, 1 candidato, 2 restrito por DFS, No-IR ou uso interno. A classificação apenas orienta a avaliação do canal. As regras de transmissão e associação continuam aplicadas pelo caminho existente. Os testes cobrem limites de largura e frequência, radar, No-IR e restrições sobrepostas. Build WDK, assinatura, catálogo e os 29 testes passaram. [Formato da lista regulatória](https://github.com/torvalds/linux/blob/master/drivers/net/wireless/ath/ath11k/wmi.h) · [Flags regulatórias do firmware](https://kernel.googlesource.com/pub/scm/linux/kernel/git/ath/ath/+/dbd94b9831bc52a1efb7ff3de841ffc3457428ce/drivers/net/wireless/ath/ath12k/wmi.h)

O Windows confirmou a seleção diferida da v0.100.144. Após o reinício, verificar e testar o driver efetivamente carregado antes de qualquer troca. Capturar a varredura e validar WPA2 e Internet pela NCM865.

**v0.100.144 e v0.100.145 — evidência em hardware e ajuste do parser:** no boot da v0.100.144, o endpoint PCIe permaneceu visível, mas o miniport retornou Código 10 (`0xC0000001`). Um único reinício do dispositivo recuperou PnP 0, seguido de varredura, WPA2-CCMP e duas consultas HTTPS vinculadas. A varredura percorreu 38 canais. A lista BSS do Windows mostrou o ponto alvo com primária de 5640 MHz e operação VHT codificada como largura 1, segmento 0 no canal 122 e segmento 1 no canal 114. Essa combinação anuncia 160 MHz contíguos, com bloco primário de 80 MHz centrado em 5610 MHz. A v0.100.145 extrai somente esse bloco primário e mantém a classificação pelas regras do firmware. O teste de regressão reproduz os centros observados. Build WDK, assinatura, catálogo e 29 testes passaram. O Windows confirmou a seleção diferida. Após o reinício, verificar e testar o driver carregado antes de qualquer troca de pacote. [API de lista BSS](https://learn.microsoft.com/en-us/windows/win32/api/wlanapi/nf-wlanapi-wlangetnetworkbsslist) · [Codificação VHT no mac80211](https://code.googlesource.com/linux/torvalds/linux/+/a35747c3107ebb8ef2749d4dabaf71c205e0d0fe/net/mac80211/util.c)

**v0.100.145 — validação da política em hardware:** após reiniciar o Windows, a NCM865 estava presente com Código 10, `ProblemStatus=0xC0000001`. A métrica do miniport registra falha na abertura etapa 3, `IPCR=0xC0000185`, com QMI na etapa 4 e três respostas. A reinicialização única do dispositivo concluiu com PnP 0 e abertura etapa 6, QMI etapa 11 e 28 respostas. A varredura ETW retornou sucesso e registrou `scan-vht80 status=0x00001608 detail=0x000215ea`, que representa 5640 MHz de primária, 5610 MHz de centro e classe 2 (restrita). O formato atual do evento não discrimina radar, No-IR e uso interno. A recepção passiva do anúncio não autoriza a transmissão nessa faixa. A conexão em 2,4 GHz no canal 8 recuperou WPA2-CCMP e passou em duas consultas HTTPS pela NCM865. Os 29 testes passaram e a v0.100.145 permanece ativa. A validação de 5 GHz precisa respeitar a política de estação para canais restritos. [Processamento de regras regulatórias no Linux Wireless](https://wireless.docs.kernel.org/en/latest/en/developers/regulatory/processing_rules.html)

**v0.100.146 — drenagem de recepção sob carga:** ao consumir um lote inteiro de 64 descritores com a estação autorizada, o worker volta a consultar os anéis sem a espera programada. No laço principal, as tarefas de controle e transmissão continuam sendo atendidas em cada passagem. Durante espera por conclusões TX, o prazo máximo e as verificações de remoção ou parada continuam valendo. A v0.100.145 mediu 40,13/34,02 e 32,63/34,75 Mbps em duas sondas HTTPS de 4 MiB pela NCM865, com 163 e 142 ms de abertura TCP/TLS. As sondas não equivalem ao Speedtest. Build WDK, assinatura, catálogo e 29 testes passaram. O Windows confirmou a seleção diferida da v0.100.146. Após reiniciar, verificar e testar o driver carregado antes de atualizar. Esta versão não altera o boot WLFW ou a política de canais.

**v0.100.146 — teste físico depois do reinício:** o firmware retornou falha inicial WLFW `0xC0000185`, a recuperação interna registrou reset bem-sucedido e a abertura concluiu com QMI 28/28 e PnP 0. O dispositivo não precisou de reinício manual. A varredura antes da associação passou, seguida por WPA2-CCMP e duas consultas HTTPS vinculadas à NCM865. Uma nova varredura durante a conexão foi recusada com `0x80000011`. As duas sondas HTTPS de 4 MiB mediram 36,25/35,34 e 39,80/35,40 Mbps. A mesma sonda na v0.100.145 havia registrado 40,13/34,02 e 32,63/34,75 Mbps. A terceira rodada da v0.100.146, com ETW, mediu 36,32/32,97 Mbps e mostrou 1.500 passagens de recepção, máximo de 53 descritores por passagem e zero lotes de 64. A mudança de espera por lote cheio não foi exercitada nessa carga. Os 29 testes automatizados passaram. Continua pendente a medição comparável de velocidade e das três latências pela NCM865.

**v0.100.147 — espera após lotes parciais de recepção:** a captura feita com a v0.100.146 teve 1.500 passagens RX, das quais 1.018 processaram entre 1 e 3 descritores, 480 entre 4 e 15, uma entre 16 e 31 e uma acima de 31, sem atingir 64. A nova versão usa uma espera de 200 microssegundos após passagens com recepção ativa e de 500 microssegundos quando a passagem não encontra dados. Um lote cheio continua sem espera adicional. A autenticação, o tratamento de canal e a recuperação WLFW seguem pelos caminhos existentes. Build WDK, assinatura, catálogo e 29 testes passaram. O Windows confirmou a seleção diferida da v0.100.147. Após o reinício, verificar e testar o driver carregado antes de nova instalação. O ganho em hardware e o custo em CPU ainda não foram medidos.

**v0.100.147 — validação pós-reinício:** o dispositivo iniciou com PnP 0 e WLFW 28/28, sem registrar falha inicial do WLFW. Passaram varredura antes da associação, WPA2-CCMP e duas consultas HTTPS pela própria NCM865. As cinco sondas HTTPS de 4 MiB mediram 28,66/33,94, 32,94/34,48, 35,91/33,98, 36,38/33,53 e 35,25/32,59 Mbps. Os tempos de abertura TCP/TLS variaram de 157 a 210 ms. A associação WPA2 permaneceu ativa. A v0.100.146 havia registrado 36,25/35,34 e 39,80/35,40 Mbps nas sondas sem ETW. A alteração da espera não demonstrou ganho nessa amostra, e o custo de CPU não foi comparado. Os 29 testes passaram. A v0.100.147 permanece ativa. A meta de vazão e as três latências do Speedtest continuam pendentes.

**v0.100.148 — preparação WMI de VHT80:** o serializador da estação agora recebe as regras do firmware, valida o bloco e aplica o menor limite de potência entre regras sobrepostas. Para VHT80, separa frequência primária e central e fixa o modo VHT80, com HT/VHT habilitados. A rotina rejeita bloco inválido, radar, No-IR e restrição de uso interno. O caminho em uso continua solicitando o modo de 2,4 GHz. Os casos automatizados conferem o comando de 80 MHz, o limite de potência, as rejeições regulatórias e os campos legados. Build WDK, assinatura e 29 testes passaram. O pacote de teste ficou local, sem alterar a versão ativa. A seleção via WDI e a negociação em 5 GHz ainda precisam ser integradas e verificadas. [Definições WMI](https://github.com/torvalds/linux/blob/master/drivers/net/wireless/ath/ath12k/wmi.h) · [Serialização do canal no ath12k](https://github.com/torvalds/linux/blob/master/drivers/net/wireless/ath/ath12k/wmi.c)

**v0.100.149 — seleção WDI de candidatos VHT80:** o seletor reaproveita o parser de VHT da varredura, cruza o canal com a frequência central, respeita a lista de PHYs da solicitação e preserva os mapas MCS anunciados. Para considerar 5 GHz, exige que o chamador forneça as regras regulatórias do firmware e que elas classifiquem todo o bloco como candidato. As verificações de SSID, BSSID, WPA2-PSK e CCMP seguem aplicadas. Os testes cobrem a seleção de um bloco permitido, a recusa de radar e de geometria incompatível, e a escolha do candidato de 2,4 GHz. O miniport ainda mantém a seleção de 5 GHz desativada em execução até completar a negociação e o cadastro do peer. Build WDK, assinatura, catálogo e 29 testes passaram. O pacote ficou local, com a v0.100.147 ativa. [Identificadores PHY do WDI no Windows 10](https://learn.microsoft.com/en-us/windows-hardware/drivers/ddi/wditypes/ne-wditypes-_wdi_phy_type)

**v0.100.150 — negociação de capacidades VHT80:** o construtor acrescenta um modo VHT80 com taxas OFDM em 5 GHz, QoS e dois fluxos espaciais MCS 0 a 7. A leitura da resposta extrai as capacidades e os mapas MCS somente quando o elemento VHT é válido e aparece uma única vez. O worker exige essa confirmação para um alvo VHT e mantém o mesmo comportamento anterior para ERP e HT20. A seleção VHT segue desativada em execução enquanto faltam o cadastro do peer no firmware e a integração das capacidades do Windows. Os testes verificam o perfil VHT80, a capacidade insuficiente do buffer e a resposta com elemento VHT duplicado. Build WDK, assinatura, catálogo e os 29 testes passaram. O pacote ficou local, com a v0.100.147 selecionada. [Mapas de MCS VHT de referência](https://kernel.googlesource.com/pub/scm/linux/kernel/git/sashal/linux-stable/+/refs/heads/for-greg-next/include/linux/ieee80211.h)

**v0.100.151 — cadastro do peer VHT80:** o comando de associação passou a incluir capacidades VHT, largura de 80 MHz, número de fluxos e mapas MCS nas direções esperadas pelo firmware, limitados ao perfil anunciado pela estação. A preparação mantém o requisito de WPA2 para liberar dados. O worker propaga o centro de 80 MHz ao configurador de canal, e o resultado WDI representa VHT em 5 GHz. Os testes exercitam mapas assimétricos, ausência do primeiro fluxo, ausência de HT e a serialização WDI. Build WDK, assinatura, catálogo e 29 testes passaram. O pacote está disponível localmente e a v0.100.147 permanece ativa. Falta anunciar a capacidade e habilitar a seleção no miniport para canais permitidos, além de validar em hardware. [Serialização WMI do peer no ath12k](https://github.com/torvalds/linux/blob/master/drivers/net/wireless/ath/ath12k/wmi.c) · [Capacidades do peer no ath12k](https://github.com/torvalds/linux/blob/master/drivers/net/wireless/ath/ath12k/mac.c)

**v0.100.152 — integração do VHT80 ao WDI:** o miniport anuncia VHT80 em 5 GHz e dois fluxos, com 585 Mbps como taxa nominal de PHY, não como resultado de desempenho. A seleção consulta uma cópia das regras do firmware obtida sob o bloqueio de sessão. O worker valida novamente as regras antes de configurar o canal. A seleção preserva WPA2-PSK/CCMP e continua avaliando os candidatos seguintes quando um bloco VHT80 é restrito. Os testes verificam a estrutura das capacidades WDI, a lista de larguras, o PHY VHT e o anúncio de dois fluxos. Build WDK, assinatura, catálogo e 29 testes passaram. O Windows confirmou a seleção diferida. Após reiniciar, verificar e testar o driver carregado antes de qualquer instalação. O teste físico deve confirmar a conectividade e informar se a rede permite a associação VHT80. [Capacidades de interface WDI](https://learn.microsoft.com/en-us/windows-hardware/drivers/network/wdi-tlv-interface-capabilities)

**v0.100.152 — validação após reinício:** a NCM865 abriu em PnP 0, com WLFW 28/28 e nenhum erro inicial ou tentativa de recuperação registrada. O Windows informou suporte a 802.11ac. A varredura visitou 38 canais e classificou a primária 5640 MHz, centro 5610 MHz, como restrita (`scan-vht80 status=0x00001608 detail=0x000215ea`). A conexão ocorreu em 802.11n no canal 8, com WPA2-CCMP, IPv4, gateway e duas consultas HTTPS pela própria NCM865. As sondas HTTPS de 4 MiB mediram 46,88/33,76 e 49,56/29,19 Mbps, com 176 e 165 ms de abertura TCP/TLS. O anúncio de 802.11ac e a alternativa de 2,4 GHz foram verificados. Nesta rodada ainda não houve associação em VHT80 nem medição comparável das três latências do Speedtest. Os 29 testes passaram. A v0.100.152 permanece ativa.

**v0.100.153 — motivos de restrição de VHT80:** a varredura registra as restrições encontradas em um evento escalar adicional, com frequência primária e flags de política. A classificação e a decisão de associação continuam usando as mesmas regras. Os testes cobrem radar, No-IR, uso interno, combinações de flags e rejeição por largura. O build, a assinatura do pacote e os 29 testes passaram na estrutura com código em `src/`. A última validação em hardware registrada permanece a da v0.100.152.

**v0.100.153 — validação após reinício e comparação com o tethering:** a tarefa agendada retomou a sessão após o logon. A NCM865 iniciou com PnP 0 e conectou com WPA2-CCMP em 802.11n no canal 8. Passaram a varredura e duas consultas HTTPS vinculadas à NCM865, inclusive após uma nova associação. O coletor preserva os eventos `scan-vht80` e `scan-vht80-restriction`. A rede de teste foi vista nos canais 8 e 128. No canal 128, a primária 5640 MHz e o centro 5610 MHz foram classificados como restritos duas vezes, com a flag `0x00000002` (`No-IR`). O pacote e as regras dos canais permaneceram os mesmos. Nas sondas HTTPS de 4 MiB pelo mesmo ponto de presença da Cloudflare, a NCM865 mediu 53,92 e 70,02 Mbps de download e 35,93 e 36,58 Mbps de upload. O tethering USB mediu 178,46 e 170,01 Mbps de download e 87,82 e 112,75 Mbps de upload. A comparação usa sockets vinculados às respectivas interfaces. Ela não é equivalente ao Speedtest da referência e não valida suas três latências. Build WDK e 29 testes passaram. O caminho VHT80 ainda exige associação e medição em um bloco permitido pelas regras do firmware. [Mecanismo de medição da Cloudflare](https://github.com/cloudflare/speedtest/blob/main/README.md) · [Processamento de regras regulatórias no Linux Wireless](https://wireless.docs.kernel.org/en/latest/en/developers/regulatory/processing_rules.html)

**Medição pareada pelo Speedtest CLI:** `-ReferenceInterfaceIndex` mede primeiro o adaptador de referência e depois a NCM865 com o mesmo servidor. O script valida as duas interfaces antes do ensaio e confere o endereço IPv4 local informado pelo cliente em cada resultado. A saída pareada só é publicada quando ambos passam. Quatro verificações que combinaram interfaces reais do Windows e respostas sintéticas passaram. Elas cobriram a saída individual, o par, índice duplicado e divergência de origem sem saída parcial. Nesta rodada, o cache do Windows apresentou apenas o canal 8 para a rede de teste. A implementação de referência do ath12k confirma que o bit 1 do mapa recebido do firmware representa `No-IR`. O caminho de rádio permanece o da v0.100.153 e a meta ainda aguarda validação em um bloco permitido. [Definições WMI do ath12k](https://kernel.googlesource.com/pub/scm/linux/kernel/git/ath/ath/%2B/dbd94b9831bc52a1efb7ff3de841ffc3457428ce/drivers/net/wireless/ath/ath12k/wmi.h)

**v0.100.154 — formato original de anúncio VHT de 160 MHz:** o parser agora aceita o formato que informa o centro de 160 MHz e deriva o centro da metade de 80 MHz que contém o canal primário. Os testes incluem primárias nas duas metades, primária fora do bloco, segundo segmento indevido e o formato revisado já aceito. O candidato de 80 MHz segue os mesmos critérios regulatórios da seleção e da configuração da estação. Build WDK, assinaturas, catálogo e os 29 testes passaram. A v0.100.153 permanece ativa porque a mudança de parser não altera a classificação do bloco já observado, e a varredura disponível nesta sessão mostrou apenas a alternativa de 2,4 GHz para a rede de teste. [Codificação VHT no mac80211](https://linux.googlesource.com/linux/kernel/git/torvalds/linux/%2B/6ec91df8aff77e2e8fe3179c1f3fc15b43a40ba3/net/mac80211/util.c)

**v0.100.154 — seleção para o próximo boot:** o Windows aceitou o pacote assinado por `DiInstallDriverW` com `DIIRFLAG_INSTALL_AS_SET` e solicitou reinício. A placa continuou em PnP 0 com a v0.100.153 e as duas interfaces passaram em HTTPS. O primeiro passo após reiniciar é verificar e testar a versão efetivamente carregada. A revisão do cadastro HT20 confirmou que o port anuncia intervalo de guarda longo. Ainda falta confirmar a capacidade local de intervalo curto antes de alterar a negociação. [Instalação diferida de drivers no Windows](https://learn.microsoft.com/en-us/windows/win32/api/newdev/nf-newdev-diinstalldriverw)

**v0.100.154 — validação após reinício:** a tarefa do Codex retomou no novo logon. O serviço do miniport iniciou, o hash do binário indicado pelo serviço bateu com o pacote assinado e o dispositivo reportou PnP 0. A varredura anterior à associação encontrou a rede de teste e repetiu a classificação `No-IR` para o bloco de 80 MHz em 5 GHz. O coletor registrou `IOException` na primeira execução após encontrar a rede. Uma nova execução com arquivo de log separado confirmou associação WPA2-CCMP em 802.11n no canal 8, IPv4, gateway e duas consultas HTTPS vinculadas à NCM865. As sondas HTTPS de 4 MiB progrediram em ambas as interfaces pelo mesmo ponto de presença. A NCM865 mediu 67,07 e 72,73 Mbps de download e 35,12 e 35,72 Mbps de upload. O tethering USB mediu 79,01 e 169,29 Mbps de download e 124,24 e 91,13 Mbps de upload. A variação entre amostras impede atribuir ganho de download à versão. O pacote testado corresponde ao build com os 29 testes aprovados. A v0.100.154 permanece ativa e a meta de desempenho segue aberta.

**v0.100.155 — intervalo de guarda curto em HT20:** a captura histórica WMI confirma suporte a HT e SGI20 na capacidade MAC/PHY de 2,4 GHz. A nova versão confere esses bits no evento do boot atual, para o mesmo rádio usado pela estação. Ela anuncia SGI20 em HT20 apenas quando presente na capacidade local e configura o peer com SGI20 somente se a resposta de associação também anunciar suporte HT válido. Uma capacidade ausente ou incompleta mantém o intervalo longo. O evento ETW registra apenas a oferta local e a escolha para o comando do peer, sem indicar a taxa efetivamente usada em cada quadro. Build WDK, pacote assinado, leitor ETW e 29 testes passaram. O Windows aceitou a instalação diferida da v0.100.155 e solicitou reinício. A capacidade efetivamente escolhida e o impacto na vazão ainda requerem teste em hardware. [Flags WMI do ath12k](https://github.com/torvalds/linux/blob/v6.12/drivers/net/wireless/ath/ath12k/wmi.h) · [Mapeamento de capacidades HT do ath12k](https://github.com/torvalds/linux/blob/v6.12/drivers/net/wireless/ath/ath12k/mac.c)

**v0.100.155 — validação após reinício:** a automação retomou no logon. A placa iniciou com PnP 0 e o hash do miniport correspondeu ao pacote assinado. A varredura, a associação WPA2-CCMP em 802.11n no canal 8 e duas consultas HTTPS pela NCM865 passaram. Com `station-ht20-sgi status=1 detail=0`, o driver confirmou suporte local e manteve o intervalo longo no cadastro. A consulta ao cache de BSS do Windows encontrou anúncios HT de 2447 MHz sem SGI20, suporte a 40 MHz ou indicação de canal secundário. O BSS de 5640 MHz anunciava SGI20 e suporte a 40 MHz no elemento HT. O firmware voltou a classificar o bloco VHT80 desse BSS como `No-IR`. Na sonda de 4 MiB, a NCM865 mediu 76,90 e 82,95 Mbps de download e 34,96 e 35,84 Mbps de upload. O tethering USB mediu 178,44, 173,91 e 171,47 Mbps de download e 103,66 e 104,90 Mbps de upload pelo mesmo ponto de presença. O intervalo curto não foi selecionado nesta conexão e as amostras não permitem atribuir ganho à mudança. A meta segue aberta. [Consulta ao cache de BSS no Windows](https://learn.microsoft.com/en-us/windows/win32/api/wlanapi/nf-wlanapi-wlangetnetworkbsslist)

**Diagnóstico da política de 5 GHz:** uma leitura offline de 14 capturas históricas com eventos regulatórios válidos encontrou somente o domínio mundial `00`. A função `NcmWmiVht80Policy`, compilada para esse teste sem carregar outro driver, devolveu `Restricted` com a flag `0x2` (`No-IR`) para os centros 5210, 5290, 5530, 5610, 5690 e 5775 MHz em todas as capturas. O registro sanitizado da v0.100.155 não contém o evento regulatório completo. Seu rastreio em hardware confirma a restrição no centro de 5610 MHz. A documentação do Windows marca como sem suporte no WDI os OIDs nativos de país e de domínio atual, e o port não tem uma fonte de configuração regulatória validada. O port mantém a política recebida do firmware. [Mapeamento de OIDs do WDI](https://learn.microsoft.com/en-us/windows-hardware/drivers/network/wdi-oid-to-wdi-message-mapping) · [Processamento regulatório no ath12k](https://github.com/torvalds/linux/blob/v6.12/drivers/net/wireless/ath/ath12k/reg.c)

**v0.100.156 — diagnóstico regulatório da varredura:** o evento `scan-reg-domain` registra dois caracteres validados em `status`, com `0x3030` para o domínio mundial e zero quando indisponível. O evento `scan-vht80-policy` registra a frequência central em `status` e a classe nos bits altos de `detail`, com as restrições nos bits baixos. Cada pedido de varredura avalia os mesmos seis centros usados pelo classificador, independentemente dos anúncios recebidos. As decisões de associação e as configurações de rádio continuam nos caminhos existentes. Build WDK, catálogo, assinaturas, leitor ETW e 29 testes passaram. O Windows aceitou a instalação diferida e solicitou reinício. A coleta no boot real ainda está pendente.

**v0.100.156 — confirmação regulatória em hardware:** o serviço carregou o binário que corresponde ao hash do pacote com os 29 testes aprovados. A automação retomou no logon e a NCM865 estava presente com PnP 0. Na varredura, `scan-reg-domain` retornou `0x3030`. Para 5210, 5290, 5530, 5610, 5690 e 5775 MHz, `scan-vht80-policy` retornou `0x00020002`, classe restrita e `No-IR`. Isso confirma no boot atual o achado das capturas históricas e exclui a troca de canal dentro desses seis blocos como forma de liberar VHT80 sob a política carregada. A rede de teste ficou visível e a conexão em 802.11n no canal 8 voltou com WPA2-CCMP, IPv4, gateway e duas consultas HTTPS pela placa. O item de desempenho de `PLAN.md` permanece aberto. Não houve nova medição de vazão nesta etapa de diagnóstico.

**Retomada quando há bloqueio externo:** o script de trabalho contínuo encerra o ciclo atual quando uma execução bem-sucedida do Codex informa que a única etapa restante depende de uma condição externa. O resultado anterior é descartado antes de cada chamada, e um erro da CLI continua a seguir a lógica de repetição. Quatro simulações em Windows PowerShell passaram: bloqueio, saída antiga, erro seguido de bloqueio e conclusão. A tarefa em curso iniciou antes dessa mudança. O novo comportamento entra em vigor no próximo lançamento do script. A v0.100.156 continua com PnP 0 e HTTPS pela interface. A condição pendente é um modo de rádio permitido pelas regras do firmware e capaz de sustentar 300 Mbps. O plano continua aberto.

**Preparação da descoberta regulatória por 802.11d:** nenhum registro SMBIOS Qualcomm do tipo `0xF8` apareceu nesta máquina. O WDI expõe países como capacidades, mas o parâmetro de configuração do adaptador não inclui o país. O firmware anuncia `WMI_TLV_SERVICE_11D_OFFLOAD`, serviço 118, em 44 capturas com `SERVICE_READY` decodificável. O parser C confirmou todas as 44 e a suíte cobre ausência do bit, tipo incorreto e comprimento truncado. O BSS de 2,4 GHz da rede de teste anunciou um elemento Country no cache do Windows. Isso identifica uma alternativa à configuração manual: usar a descoberta 802.11d do firmware e validar o evento de regras que ele retornar. `scan-reg-domain` passa a indicar no campo `detail` se o serviço está disponível. O build WDK e os 29 testes passaram. O firmware ainda não foi solicitado a executar a descoberta 802.11d pelo port, e a v0.100.156 continua instalada. O encerramento pendente da instância antiga da automação foi confirmado, com a tarefa habilitada e em estado `Ready`. [Mapa de serviços WMI do ath12k](https://github.com/torvalds/linux/blob/master/drivers/net/wireless/ath/ath12k/wmi.c) · [Descoberta 802.11d do ath12k](https://github.com/torvalds/linux/blob/master/drivers/net/wireless/ath/ath12k/mac.c) · [Configuração do adaptador WDI](https://learn.microsoft.com/en-us/windows-hardware/drivers/network/oid-wdi-set-adapter-configuration)

**v0.100.157 — tentativa de descoberta 802.11d em hardware:** após uma varredura bem-sucedida e antes da associação, o worker tenta uma vez a descoberta se o firmware anunciar o serviço e o domínio inicial for `00`. A tentativa aguarda até três segundos e solicita a parada quando a transferência de início foi consumida e a resposta chegou ou expirou. O evento `scan-11d-probe` registra o status e, quando válido, o código de país; `scan-11d-stop` registra o estado da transferência de parada. A descoberta não troca a lista de canais usada pelo port. Os testes cobrem os comandos de início e parada, o evento de país e a recusa de código mundial e de resposta truncada. Build WDK, pacote assinado, leitor ETW e 29 testes passaram. O Windows aceitou a seleção diferida e solicitou reinício. O teste após o boot deve comprovar a resposta do firmware e a conectividade antes de qualquer nova instalação. [Comandos de descoberta 802.11d no ath12k](https://github.com/torvalds/linux/blob/master/drivers/net/wireless/ath/ath12k/wmi.c)

**v0.100.157 — resultado da descoberta após o boot:** o hash do miniport correspondeu ao pacote assinado. O primeiro rastreio manual começou depois da varredura automática. Uma sessão ETW aberta antes de um único reinício do adaptador registrou domínio `00`, suporte 802.11d, varredura bem-sucedida, `scan-11d-probe status=0xc00000b5 detail=0` e `scan-11d-stop status=0`. A parada foi consumida pelo firmware e nenhum código de país chegou na janela atual. Após reconectar o perfil salvo, PnP 0, associação e duas consultas HTTPS vinculadas à placa voltaram a passar. A diferença de ordem em relação ao ath12k é uma hipótese verificável para a próxima revisão: permitir que a descoberta acompanhe a varredura principal, sem reutilizar o buffer DMA antes da devolução e com parada explícita antes da associação. O resultado atual não autoriza atualizar a lista regulatória. [Ordem de varredura no ath12k](https://github.com/torvalds/linux/blob/master/drivers/net/wireless/ath/ath12k/mac.c)

**v0.100.158 — descoberta 802.11d durante a varredura principal:** o worker publica o comando 802.11d apenas após o início da varredura e após o firmware consumir a transferência anterior de CE3. O mesmo loop processa os eventos de varredura e de país. Após uma varredura concluída com sucesso, o worker aguarda a resposta por até 1,2 segundo, dentro do prazo original da varredura, e solicita a parada antes de concluir a tarefa. O resultado é preservado no worker e reaparece como `scan-11d-last` nas varreduras seguintes. Isso permite lê-lo mesmo se a varredura inicial ocorreu antes da coleta. O resultado ainda serve como evidência, mantendo-se as regras do boot para associação. Build WDK, leitor ETW, pacote assinado e os 29 testes passaram. O Windows aceitou a instalação diferida e solicitou reinício. A descoberta no hardware ainda requer validação. [Ordem de descoberta 802.11d no ath12k](https://github.com/torvalds/linux/blob/master/drivers/net/wireless/ath/ath12k/mac.c)

**v0.100.158 — retorno da descoberta em hardware:** PnP 0 e o hash do miniport bateu com o pacote assinado. O evento preservado retornou `scan-11d-last status=0xc0000001 detail=0x00005242`: o status pertence à varredura que abrigou a tentativa, e `0x5242` é `BR` em ordem little-endian. O cache de BSS da rede anunciou o mesmo país em 2447 e 5640 MHz e o Windows tem Brasil como região configurada. A primeira varredura não teve o evento de parada capturado. Na coleta posterior, a varredura passou, a rede apareceu, houve associação WPA2-CCMP no canal 8 e duas consultas HTTPS pela NCM865 passaram. O firmware ainda aparece com domínio `00`, pois esta versão apenas observou a indicação. A próxima revisão deve testar a transação de atualização de país para o WCN7850 e validar a lista que o firmware entregar, conservando as restrições de cada regra. [Atualização do país no WCN7850](https://lists.infradead.org/pipermail/ath12k/2025-February/005805.html)

**v0.100.159 — consulta regional após descoberta:** o worker envia `WMI_SET_CURRENT_COUNTRY_CMDID` uma vez, depois de parar a descoberta 802.11d, com o código alfabético devolvido pelo firmware e o identificador do rádio já usado pela estação. A resposta aceita para diagnóstico precisa ter o país solicitado e uma lista de TLVs válida com regra de 2,4 GHz. O rastreio preserva o tipo de evento recebido, o resultado da transação e as classes e flags dos seis centros VHT80 do formato aceito. O port continua selecionando e configurando o canal com as regras do boot. Os testes cobrem serialização, país incorreto, tabela sem regra e evento truncado. Build WDK, leitor ETW, pacote assinado e 29 testes passaram. O Windows aceitou a instalação diferida e solicitou reinício. A classificação da resposta real continua pendente. [Comando de país no ath12k](https://github.com/torvalds/linux/blob/master/drivers/net/wireless/ath/ath12k/wmi.c)

**v0.100.159 — tabela regional confirmada em hardware:** PnP 0 e o hash do miniport instalado correspondeu ao binário assinado. A transação retornou `0x3a001`, cabeçalho `0x02610038`, status 0 e país `BR`. O classificador devolveu os seguintes resultados para os centros de 80 MHz: 5210 com uso interno, 5290 com uso interno e radar, 5530, 5610 e 5690 com radar, e 5775 como candidato com flags zero. São resultados da tabela devolvida pelo firmware e do classificador atual, sem associação de 5 GHz nesta rodada. A varredura seguinte, a associação e duas consultas HTTPS vinculadas à NCM865 passaram. A medição de vazão em VHT80 e as três latências comparáveis de `PLAN.md` continuam pendentes. [Flags regulatórias WMI](https://github.com/torvalds/linux/blob/master/drivers/net/wireless/ath/ath12k/wmi.h)

**v0.100.160 — publicação das regras regionais:** após a transação concluída, o worker publica uma cópia estável da tabela pelo bloqueio da estação e invalida a lista de canais da varredura. O seletor WDI recebe uma cópia sincronizada enquanto a sessão permanece publicada. A configuração do rádio revalida o candidato com a tabela efetiva. Na ausência de resposta confirmada, o worker usa a tabela do boot. Para HT20, regras sobrepostas passam a aplicar o menor limite de potência e a preservar as restrições incidentes. A prova de unidade cobre uma sobreposição de radar, limites diferentes e largura insuficiente. Build WDK, pacote assinado e 29 testes passaram. O Windows aceitou a instalação diferida e solicitou reinício. A operação da nova tabela em hardware ainda está pendente.

**v0.100.160 — tabela efetiva e teste após reinício:** PnP 0 e hash do miniport correspondente ao pacote assinado. A varredura registrou domínio efetivo `BR`; 5775 MHz foi candidato com flags zero, e o bloco de 5610 MHz permaneceu restrito por radar. A rede de teste foi vista nos canais 8 e 128 e a conexão em 802.11n no canal 8 passou em WPA2-CCMP e duas consultas HTTPS vinculadas à placa. Na sonda pareada de 4 MiB, a NCM865 mediu 44,52 Mbps de download e 34,05 e 34,14 Mbps de upload. O tethering mediu 163,76 e 7,75 Mbps de download e 67,28 e 91,26 Mbps de upload. A dispersão no download e a amostra pequena não permitem estimar evolução de velocidade. O testador pareado do Speedtest ainda precisa produzir as três latências comparáveis depois de uma associação VHT80 em um bloco candidato.

**v0.100.160 — associação VHT80 após ajuste do ponto de acesso:** a varredura confirmou o domínio BR, a primária de 5745 MHz e o centro de 5775 MHz. A coleta registrou associação concluída, WPA2-CCMP, 802.11ac no canal 149 e HTTPS pela própria interface após receber IPv4. Medições HTTPS alternadas entre as interfaces, no mesmo ponto de presença e com 4 MiB por transferência, deram cinco amostras por direção. NCM865: descarga 34,83–47,98 Mbps (mediana 44,45) e envio 42,10–43,26 Mbps (42,61). Tethering: descarga 151,58–171,08 Mbps (162,30) e envio 92,70–105,03 Mbps (98,59). Na coleta ETW separada, 5.401 lotes RX tiveram máximo de 54 descritores e 158 amostras de cursores TX tiveram valores iguais. Os contadores não identificaram o gargalo. A taxa exibida pelo Windows foi incompatível com o modo 802.11ac e foi descartada como métrica. A sonda HTTPS não valida as latências do Speedtest. A suíte completa passou em 29 testes. A v0.100.160 continua em uso.

**v0.100.160 — Speedtest Web pareado:** uma rodada por interface no servidor Life Tecnologia (Marília), em modo multi, após associação 802.11ac no canal 149. O tethering mediu 333,57 Mbps de download, 216,45 Mbps de upload e latências ociosa/download/upload de 4/89/167 ms. A NCM865 mediu 57,05 e 44,18 Mbps e 3/5/412 ms. A rota para o servidor foi conferida para cada rodada e as conexões TCP observadas usaram a interface correspondente. Para o teste Wi-Fi, a métrica IPv4 da NCM865 foi reduzida temporariamente e a configuração automática foi restaurada. As vazões da placa foram 17,1% e 20,4% da referência. Capturas brutas e identificadores foram mantidos fora do Git.

**v0.100.160 — latência local durante carga HTTPS:** a rota IPv4 até o modem e os sockets HTTPS usaram a NCM865. Três fases de cerca de nove segundos, com dois fluxos HTTPS vinculados nas fases de carga. Em repouso, mediana/P95 de 2/2 ms e 18 de 18 respostas ICMP. Sob download, 25/65 ms e 15 de 17 respostas. Sob upload, 75/92 ms e 10 de 17 respostas. Cada sonda teve prazo de 700 ms. Os percentis consideram as respostas recebidas. Esta rodada detecta pressão no caminho local, sem atribuir sua causa ou substituir a comparação do Speedtest.

**v0.100.161 — medição do serviço TX:** a v0.100.160 seguia instalada com PnP 0, associada em 802.11ac, WPA2 e canal 149. Em uma carga de quatro transferências HTTPS simultâneas, o rastreio antigo registrou apenas os cursores observados no caminho de envio individual. Os saltos entre amostras não permitem inferir o tamanho de cada lote. A versão nova mede o tempo de serviço do worker, incluindo a espera por conclusão e os callbacks, e o número publicado com base no avanço da sequência. A medida não inclui o tempo de espera anterior no TAL. A coleta usa apenas escalares. Build WDK, leitor ETW, assinatura, catálogo e 29 testes passaram. O Windows aceitou a instalação diferida e solicitou reinício. Tethering USB indisponível neste ciclo.

**v0.100.161 — validação e saturação dos lotes de TX:** hash do miniport correspondeu ao pacote assinado. PnP 0, varredura, associação WPA2-CCMP em 802.11ac no canal 149, IPv4 e HTTPS vinculado passaram. Em três fases de cerca de nove segundos, o ping até o modem teve mediana/P95 de 2/3, 35/159 e 87/165 ms, com 18/18, 17/17 e 17/17 respostas. As fases de carga mantiveram dois fluxos HTTPS. Sob download, 3.949 passagens de oito descritores tiveram mediana/P95 de 2,085/2,795 ms. Sob upload, foram 4.554 de 4.588 passagens, com 2,109/2,209 ms. A medida cobre o serviço no worker e não o tempo anterior na fila do TAL.

**v0.100.162 — lote de doze descritores:** a fila autorizada e os buffers DMA do lote passam de oito para doze. Os anéis mantêm 16 entradas e o código continua aguardando consumo e conclusão confirmados antes de reutilizar DMA. O teste de cursores cobre o limite em uma volta do anel e a rejeição de um avanço maior. Build WDK, assinatura, catálogo e 29 testes passaram. O Windows selecionou o pacote pelo instalador diferido e solicitou reinício. Medir o efeito da mudança sobre vazão e latência após conferir a versão carregada.

**v0.100.162 — validação dos lotes de doze:** a versão instalada correspondeu ao pacote assinado. PnP 0, varredura, associação WPA2-CCMP em 802.11ac no canal 149 e HTTPS vinculado passaram. No Speedtest Web, Life Tecnologia (Marília), modo Multi, a rota e as conexões TCP do servidor foram confirmadas pela NCM865. Uma rodada mediu 80,65/63,71 Mbps de download/upload e 3/5/378 ms ociosa/sob download/sob upload. A referência da v0.100.160 no mesmo servidor foi 57,05/44,18 Mbps e 3/5/412 ms, em outra sessão. Sem tethering disponível, a meta aplicável ainda não foi atingida. Na sonda HTTPS local, as medianas/P95 ao modem foram 2/3, 36/86 e 52/117 ms, com 18/18, 17/17 e 17/17 respostas. Sob upload, houve 4.544 lotes de doze em 4.610 passagens e mediana/P95 de serviço de 2,067/2,571 ms para lotes cheios.

**v0.100.163 — ampliação dos anéis de transmissão:** TCL de TX e WBM de conclusão passam para 32 entradas, preservando as reservas DMA e os offsets dos ponteiros. Os caminhos de envio individual e em lote usam o mesmo tamanho circular, e o lote autorizado admite até 24 descritores. Os demais anéis continuam com as dimensões anteriores. Os testes cobrem o retorno circular com um lote cheio e a rejeição de avanço excessivo. Build WDK, assinatura, catálogo e 29 testes passaram. O Windows aceitou a seleção diferida e solicitou reinício. Confirmar o funcionamento em hardware antes de avaliar o desempenho.

**v0.100.163 — validação dos lotes de 24:** hash do miniport correspondente, PnP 0, cinco redes enumeradas, WPA2-Personal em 802.11ac no canal 149 e HTTPS pela interface. No Speedtest Web em Life Tecnologia (Marília), modo Multi, rota e conexões TCP usaram a NCM865. Uma rodada mediu 65,43/121,72 Mbps e 3/6/322 ms em repouso, sob download e sob upload. A v0.100.162 mediu 80,65/63,71 Mbps e 3/5/378 ms em outra sessão no mesmo servidor. O ping local mediu medianas/P95 de 2/31, 14/32 e 36/72 ms, com 18/18, 17/17 e 17/17 respostas. Na carga HTTPS de upload, 3.578 de 3.831 passagens atingiram 24 descritores, com mediana/P95 de 2,108/2,640 ms. Tethering indisponível nesta sessão e meta absoluta pendente.

**v0.100.164 — lotes de 40:** a fila autorizada passa a 40 descritores e a geometria compartilhada de TCL de TX e WBM de conclusão passa a 64 entradas. Cada anel de 2 KiB cabe em sua reserva de 4 KiB. O código conserva a condição de consumo e conclusão antes de reutilizar a memória DMA. O teste de cursores cobre o retorno circular com o lote completo e a rejeição de avanço excessivo. Build WDK, assinatura, catálogo e 29 testes passaram. O Windows aceitou a seleção diferida e solicitou reinício.

**v0.100.164 — validação dos lotes de 40:** hash do miniport correspondente, PnP 0, cinco redes enumeradas, WPA2-Personal em 802.11ac no canal 149 e dois testes HTTPS pela interface. O Speedtest Web Multi no mesmo servidor de referência confirmou conexões TCP pela NCM865. As duas rodadas mediram 31,65/176,20 e 92,31/174,96 Mbps e latências ociosa/download/upload de 3/7/268 e 3/6/252 ms. Na sonda de ping sob HTTPS, medianas/P95 ao modem de 2/45, 26/48 e 28/66 ms com 18/18, 17/17 e 17/17 respostas. Sob upload, 2.493 de 2.929 passagens TX publicaram 40 descritores e a mediana/P95 dos lotes cheios foi de 2,550/3,141 ms. O rastreio RX da segunda rodada Web teve P95 de 19 descritores e 2 lotes de 64 em 36.892 passagens. O download variou entre as rodadas e ficou abaixo da meta. O tethering estava indisponível.

**v0.100.165 — diagnóstico da recepção sob carga:** quando uma entrada RX já está publicada e o cursor de consumo salvo está atrasado, o worker faz uma nova leitura validada do cursor no caminho autorizado. Processa a entrada apenas após o cursor confirmar o consumo. Se a confirmação continuar pendente, adia a entrada. A versão registra somente contagens de releitura, recuperação, tentativa e aceitação na fila TAL. Build WDK, leitor ETW, assinatura, catálogo e 29 testes passaram. O Windows aceitou a instalação diferida e solicitou reinício. O efeito da mudança ainda precisa ser medido em hardware.

**v0.100.165 — validação de RX em hardware:** hash do miniport correspondente, PnP 0, cinco redes enumeradas, WPA2-Personal em 802.11ac no canal 149 e HTTPS vinculado. Speedtest Web Multi em Life Tecnologia (Marília), com rota e conexões TCP confirmadas pela NCM865, mediu 49,69/172,34 Mbps e 3/6/72 ms. Na sonda HTTPS, ping ao modem com mediana/P95 de 2/7, 27/74 e 11/41 ms, com respostas 18/18, 17/17 e 17/17. Entraram na fila TAL 80.984 de 80.984 tentativas sob download e 23.083 de 23.083 sob upload. Nenhuma releitura do cursor nem lote RX cheio nessas fases. Os contadores cobrem a entrada na fila, antes da retirada pelo WDI.

**v0.100.166 — indicação passiva de lotes RX:** os dados autorizados usam a indicação passiva normal do WDI. Cada NBL entregue fica válido até a devolução pelo callback existente, com proteção de rundown. A indicação imediata de autenticação mantém o modo de recursos limitados. O teste TAL cobre devolução após o retorno da indicação e verifica que o buffer e sua referência continuam válidos até o callback. Build WDK, assinatura, catálogo e 29 testes passaram. O Windows aceitou a seleção diferida e solicitou reinício. [Contrato da indicação RX do WDI](https://learn.microsoft.com/en-us/windows-hardware/drivers/ddi/dot11wdi/nc-dot11wdi-ndis_wdi_rx_inorder_data_ind)

**v0.100.166 — validação da indicação passiva:** hash e versão confirmados, PnP 0, cinco redes listadas, conexão WPA2-Personal em 802.11ac no canal 149 e HTTPS pela placa. Speedtest Web Multi em Life Tecnologia (Marília), com rota e conexões TCP confirmadas pela NCM865, mediu 43,12/174,13 Mbps e 3/8/267 ms. Na sonda HTTPS, medianas/P95 até o modem foram 2/3, 9/91 e 30/55 ms, com 18/18, 17/17 e 17/17 respostas. As 63.112 tentativas sob download e 24.134 sob upload entraram na fila TAL. Não houve releituras do cursor nas três fases. O ganho de download não foi demonstrado nesta rodada. Tethering indisponível.

**v0.100.167 — anúncio de agregação VHT condicionado ao firmware:** lê o expoente A-MPDU no TLV base de SERVICE_READY com validação de cabeçalho, tamanho e trailer. Para VHT80, anuncia o menor expoente entre o valor informado e 2, equivalente a até 32.767 bytes por agregado. O valor padrão permanece zero quando o TLV não é reconhecido. As capacidades de tamanho de MPDU individual e MCS mantêm a codificação anterior. O rastreio registra o expoente informado e o anunciado. Testes cobrem TLV truncado, trailer que invade o TLV, codificação do limite e rejeição de expoente acima do teto. Build WDK, leitor ETW, assinatura, catálogo e 29 testes passaram. O Windows aceitou a seleção diferida e solicitou reinício. [Formato do evento SERVICE_READY](https://codebrowser.dev/linux/linux/drivers/net/wireless/ath/ath12k/wmi.h.html#2607)

**v0.100.167 — confirmação do expoente VHT:** hash e versão confirmados, PnP 0. Varredura e nova associação passaram, com WPA2-CCMP em 802.11ac no canal 149 e HTTPS pela própria interface. O evento ETW registrou 7 para a capacidade do firmware e 2 para o anúncio do driver. Uma rodada do Speedtest Web Multi em Life Tecnologia (Marília), com rota e conexões TCP confirmadas pela NCM865, mediu 54,93/173,94 Mbps e 3/8/229 ms. Na sonda HTTPS, medianas/P95 ao modem de 2/4, 21/47 e 19/58 ms, com 18/18, 17/17 e 17/17 respostas. O download Web ficou abaixo de 150 Mbps e a latência sob upload ficou acima de 50 ms. Tethering indisponível.

**v0.100.168 — teste de A-MPDU VHT até 65.535 bytes:** eleva o teto local de 2 para 3 com base no expoente 7 informado pelo firmware na v0.100.167. O anúncio continua limitado à capacidade reportada. A codificação do expoente 3 e a rejeição de 4 foram verificadas nos testes de unidade. Build WDK, assinatura, catálogo e 29 testes passaram. O Windows aceitou a seleção diferida e solicitou reinício. Medir desempenho e confirmar a negociação em hardware após o boot.

**v0.100.168 — agregação de 65.535 bytes:** confirmação de hash, PnP 0, varredura, associação WPA2-CCMP e HTTPS vinculados pela placa em 802.11ac no canal 149. ETW confirmou expoente 7 informado pelo firmware e 3 anunciado pelo driver. No Speedtest Web Multi em Life Tecnologia (Marília), rota e conexões TCP usaram a NCM865. Uma rodada mediu 116,63/173,95 Mbps e latências ociosa/download/upload de 3/7/238 ms. A v0.100.167 mediu 54,93/173,94 Mbps em outra sessão. Na sonda HTTPS com ping até o modem, medianas/P95 de 2/2, 6/52 e 18/43 ms, com 18/18, 17/17 e 14/17 respostas. Tethering indisponível. O download da rodada subiu, mas ainda falta confirmar repetibilidade e cumprir a meta.

**v0.100.169 — intervalo de guarda curto em VHT80:** o driver inclui SGI80 na solicitação de associação quando a capacidade base do firmware anuncia o recurso. O cadastro do peer habilita SGI80 quando a resposta do ponto de acesso também o suporta. O código preserva o teto A-MPDU de 65.535 bytes e as alterações ficam no caminho VHT80. Os testes exercitam a serialização do bit SGI80 junto ao expoente 3. Build WDK, leitor ETW, assinatura, catálogo e 29 testes passaram. O Windows aceitou a seleção diferida e solicitou reinício. [Cadastro VHT do ath12k](https://code.googlesource.com/linux/torvalds/linux/%2B/8abc1c8badc11c859bb4ba43211611347e59c55c/drivers/net/wireless/ath/ath12k/mac.c)

**v0.100.169 — SGI80 e latência sob saturação:** o hash do miniport instalado correspondeu ao pacote. O primeiro boot registrou Código 10, etapa 3, IPCR 0xC0000185, QMI etapa 4 e três respostas. Uma reinicialização PnP recuperou PnP 0, etapa 6 e QMI 28/28. A varredura e a nova associação em 802.11ac no canal 149 concluíram e duas consultas HTTPS pela NCM865 passaram. ETW registrou expoente 7 do firmware, 3 no anúncio e suporte SGI80 local e do ponto de acesso, com o recurso habilitado no cadastro. O Speedtest Web Multi em Life Tecnologia (Marília) confirmou rota e conexões pela NCM865. Duas rodadas sem tethering e sem QoS mediram 177,69/164,13 e 188,83/159,30 Mbps e latências ociosa/download/upload de 3/11/259 e 3/13/254 ms. Na segunda, ping ao modem sob upload teve mediana/P95 de 269/375 ms, com 8/17 respostas. Com QoS TCP de 155 Mbps, restrita aos IPv4 da NCM865 e do servidor, uma rodada mediu 131,63/150,58 Mbps e 3/10/223 ms. O ping sob upload teve mediana/P95 de 11/62 ms e 19/21 respostas. A regra temporária foi removida e a ausência foi confirmada. A diferença entre ICMP ao modem e latência Web indica que o ensaio com QoS reduziu uma parcela local observável do atraso. [Políticas temporárias do Windows](https://learn.microsoft.com/en-us/powershell/module/netqos/new-netqospolicy)

**v0.100.170 — atualização agrupada do cursor WBM:** o worker publica de uma vez o avanço das conclusões TX que já conseguiu revalidar em uma passagem, em vez de escrever no registrador após cada descritor. Em caso de conclusão inválida, publica somente o avanço das entradas já confirmadas e mantém a recuperação existente. O consumo pelo TCL e a correspondência de cada conclusão continuam sendo verificados antes da reutilização dos buffers DMA. Build WDK, assinatura, catálogo e 29 testes passaram. O Windows aceitou a instalação diferida e solicitou reinício. Medir tempo de serviço TX e latência sob upload na placa.

**v0.100.170 — latência local simultânea ao Speedtest:** PnP 0 no primeiro boot, hash do miniport correspondente, cinco redes enumeradas, WPA2-Personal em 802.11ac no canal 149 e duas consultas HTTPS vinculadas à placa. Speedtest Web Multi em Life Tecnologia (Marília) mediu 116,42/179,50 Mbps e 3/8/253 ms, com até sete conexões TCP comprovadas pela interface. Sem tethering. Durante upload, ping mediano/P95 de 239/405 ms até o modem e 248/414 ms até um destino público distinto, com 12/21 respostas em cada destino. Sob download, 6/32 ms até o modem e 16/42 ms até o destino público. O rastreio da rodada registrou 6.434 passagens TX de 40 descritores, com mediana/P95 de 2,351/3,363 ms. O aumento do atraso já aparece no caminho até o modem. O Speedtest em uma rodada continua insuficiente para separar variação entre sessões de um efeito da mudança.

**v0.100.171 — espaçamento experimental dos lotes TX:** adia a próxima passagem TX autorizada em função dos bytes nativos publicados no lote anterior. O intervalo usa o relógio monotônico de alta resolução e a taxa experimental de 160 Mbps, escolhida perto da faixa de 155 Mbps que reduziu a latência local no ensaio temporário de QoS. Durante o intervalo, o worker consulta recepção e controle entre esperas de até 200 microssegundos e atende solicitação de parada. O teste preserva o processamento de autenticação e a confirmação de consumo e conclusão antes de reutilizar DMA. Build WDK, assinatura, catálogo e 29 testes passaram. O Windows aceitou a seleção diferida e solicitou reinício. O efeito sobre vazão e latência depende do ensaio em hardware.

**v0.100.171 — avaliação do espaçamento TX:** versão e hash confirmados, PnP 0 no boot, cinco redes enumeradas, WPA2 em 802.11ac no canal 149 e duas consultas HTTPS vinculadas. Speedtest Web Multi em Life Tecnologia (Marília), com rota pela NCM865 e até oito conexões TCP confirmadas, mediu 79,74/135,56 Mbps e latências ociosa/download/upload de 3/6/305 ms. Durante upload, o ping até o modem mediu mediana/P95 de 323/485 ms e até um destino público distinto 332/495 ms, com 12/20 respostas em cada um. O ETW registrou 4.919 passagens de 40 descritores, com mediana/P95 de serviço TX de 2,218/2,808 ms. A rodada ficou abaixo da vazão da v0.100.170 e acima da latência sob upload observada nela. O tethering USB estava indisponível.

**v0.100.172 — restauração do agendamento TX:** retira o espaçamento experimental de 160 Mbps entre publicações de lotes. O código de `src/mhiboot.c` voltou ao estado exato da v0.100.170, incluindo a atualização agrupada do cursor WBM e as guardas de conclusão e reutilização DMA. A revisão do pacote permite selecionar a restauração pelo instalador diferido. Build WDK, assinatura, catálogo e 29 testes passaram. O Windows aceitou a seleção e solicitou reinício. Validar a restauração em hardware antes de experimentar outra política de envio.

**v0.100.172 — validação da restauração TX:** versão e hash confirmados, PnP 0, varredura concluída, cinco redes enumeradas, associação WPA2-Personal em 802.11ac no canal 149 e HTTPS pela própria placa. Uma rodada Multi em Life Tecnologia (Marília), com rota e até sete conexões confirmadas na NCM865, mediu 57,17/171,32 Mbps e latências ociosa/download/upload de 3/9/230 ms. Ping ao modem durante download teve mediana/P95 de 14/45 ms e 19/19 respostas. Durante upload, 231/363 ms e 10/16 respostas. A vazão de upload recuperou frente à rodada com espaçamento, mas a latência e o download permanecem fora da meta. O tethering estava indisponível.

**v0.100.173 — idade dos quadros na fila TAL:** mede o intervalo desde a entrada na fila do TAL até a retirada para serviço, com relógio monotônico de alta resolução sob o bloqueio existente. O evento de cada lote autorizado contém a idade do primeiro e do último quadro. A medida separa a residência dentro do TAL do serviço da passagem e permite comparar ambas com o ping ao modem. Quadros que ainda estão na fila do Windows antes da entrega ao TAL ficam fora dessa medida. O teste cobre a ordem dos tempos em um lote cheio. Build WDK, leitor ETW, assinatura, catálogo e 29 testes passaram. O Windows aceitou a instalação diferida e solicitou reinício.

**v0.100.173 — tempo de fila TX em hardware:** versão e hash confirmados, PnP 0, varredura e associação WPA2-Personal em 802.11ac no canal 149. Listou cinco redes e duas consultas HTTPS vinculadas passaram. Speedtest Web Multi em Life Tecnologia (Marília), rota pela NCM865 e sete conexões TCP simultâneas confirmadas, mediu 74,60/159,62 Mbps e latências ociosa/download/upload de 3/6/265 ms. Tethering indisponível. Ping ao modem sob upload teve mediana/P95 de 280/428 ms, com 12/21 respostas. A coleta ETW de toda a rodada teve 8.489 medições de idade. Quadros mais antigos tiveram mediana/P95 de 0,073/2,417 ms e máximo de 64,711 ms. Quadros mais novos tiveram 0,034/0,559 ms e máximo de 21,921 ms. Em 5.787 lotes de 40, o serviço TX teve mediana/P95 de 2,655/4,578 ms. Os tempos típicos na fila TAL e no serviço TX são pequenos em relação ao ping sob upload. A captura não mede a espera anterior à admissão no TAL ou o tempo de processamento no modem.

**v0.100.174 — teste de agregado VHT maior:** aumenta o teto local do expoente A-MPDU de 3 para 4, equivalente a 131.071 bytes no anúncio. A capacidade informada pelo firmware continua limitando o valor. O teste de serialização confirma o expoente 4 junto do bit SGI80 e rejeita um expoente acima do teto. Build WDK, assinatura, catálogo e 29 testes passaram. O Windows aceitou a seleção diferida e solicitou reinício. Confirmar anúncio e medir download antes de atribuir ganho à mudança.

**v0.100.174 — agregado de 131.071 bytes e desempenho:** hash do miniport correspondente, PnP 0, varredura e nova associação WPA2 em 802.11ac no canal 149 com acesso HTTPS vinculado. ETW confirmou expoentes 7 no firmware e 4 no anúncio, com SGI80 habilitado. Duas rodadas do Speedtest Web Multi em Life Tecnologia (Marília), com rota e sete conexões TCP simultâneas pela NCM865, mediram 24,03/145,03 e 19,41/150,87 Mbps e latências ociosa/download/upload de 14/20/19 e 14/18/18 ms. Ping ao modem sob upload com mediana/P95 de 6/40 e 8/42 ms, com 26/27 e 24/24 respostas. Sob download, mediana/P95 de 12/24 e 7/12 ms, com 13/13 e 3/3 respostas. Tethering USB indisponível. As duas rodadas mostram latência baixa e download abaixo da meta. O efeito do expoente sobre a diferença frente às versões anteriores ainda requer comparação controlada.

**v0.100.175 — mapa de taxas VHT:** anuncia MCS 0–9 nas duas cadeias já usadas pela NCM865, seguindo a construção do mapa VHT do ath12k. O cadastro WMI preserva cada mapa do ponto de acesso no campo correspondente, com o máximo de duas cadeias. Os testes conferem a serialização do anúncio e a orientação de mapas assimétricos. A agregação local continua limitada ao expoente 4. Build WDK, leitor ETW, assinatura, catálogo e 29 testes passaram. O Windows aceitou a seleção diferida e solicitou reinício. [Capacidades VHT no ath12k](https://kernel.googlesource.com/pub/scm/linux/kernel/git/torvalds/linux.git/+/0de672c7e1920acc5675d0dd22718c4f6e6b4447/drivers/net/wireless/ath/ath12k/mac.c) [Serialização WMI do peer](https://kernel.googlesource.com/pub/scm/linux/kernel/git/torvalds/linux/+/b28fb1f2ef45eeef1cd2c23149b50d184d545a3e/drivers/net/wireless/ath/ath12k/wmi.c)

**v0.100.175 — confirmação dos mapas VHT:** hash correspondente, PnP 0, varredura e associação WPA2 em 802.11ac no canal 149, seguida de duas consultas HTTPS pela NCM865. O AP anunciou mapas RX/TX 0xfffa (MCS 0–9 em duas cadeias), com SGI80 habilitado e expoentes de agregado 7 no firmware e 4 no anúncio. O Speedtest Web Multi em Life Tecnologia (Marília) teve rota e até sete conexões TCP confirmadas na NCM865. Mediu 22,11/152,26 Mbps e 11/19/20 ms. Ping ao modem sob upload teve mediana/P95 de 7/39 ms e 28/29 respostas. A sonda vinculada à NCM865 na Cloudflare, com duas transferências simultâneas de 4 MiB por fase, estimou 68,95/116,78 Mbps pela carga concluída e tempo total. Ping ao modem sob download e upload teve medianas/P95 de 20/58 e 21/40 ms, com 17/17 respostas nas duas fases. Tethering indisponível. A diferença entre destinos não permite atribuir o download baixo a uma única causa.

**v0.100.176 — controle com agregado de 65.535 bytes:** restaura o teto A-MPDU VHT do expoente 4 para 3 e conserva os mapas MCS da v0.100.175. O teste volta a rejeitar expoente 4 no anúncio local. Esta comparação isola a alteração do teto entre dois pacotes, com variação entre sessões ainda possível. Build WDK, assinatura, catálogo e 29 testes passaram. O Windows aceitou a seleção diferida e solicitou reinício. Validar negociação e medir nos dois destinos após o boot.

**v0.100.176 — controle do teto de agregação:** o hash instalado correspondeu ao pacote. PnP 0, varredura, associação WPA2 em 802.11ac no canal 149 e HTTPS pela placa passaram. ETW confirmou expoentes 7 do firmware e 3 no anúncio, mapas RX/TX do ponto de acesso 0xfffa e SGI80 habilitado. O Speedtest Web Multi em Life Tecnologia (Marília) usou a rota da NCM865. Após o teste ainda havia quatro conexões TCP recentes ao servidor com origem nessa interface. Uma rodada mediu 29,41/136,74 Mbps e latências ociosa/download/upload de 14/26/17 ms. Na Cloudflare, com duas transferências de 4 MiB simultâneas, obteve-se cerca de 68,84/116,43 Mbps agregados. Ping até o modem em download e upload teve medianas/P95 de 27/53 e 26/42 ms, com 17/17 e 15/17 respostas. Sob download, 61.254 descritores foram identificados como buffers válidos. Das 59.854 tentativas de enfileiramento, todas foram aceitas. A diferença entre buffers válidos e tentativas inclui tráfego inelegível antes da fila TAL. Tethering indisponível.

**v0.100.177 — consulta única do buffer RX e contagem de validação:** a identificação do buffer e o comprimento elegível são apurados a partir da mesma cópia do descritor. A validação da identidade DMA, do comprimento, da proteção e da sequência permanece no caminho existente, assim como o tratamento de reposição. O novo evento conta descritores elegíveis e tentativas de entrega depois da validação do quadro. Os testes distinguem buffer válido com comprimento inelegível e descritor sem buffer válido. Build WDK, leitor ETW, assinatura, catálogo e 29 testes passaram. O Windows aceitou a instalação diferida e solicitou reinício.

**v0.100.177 — elegibilidade RX medida:** hash do miniport correspondente, PnP 0, varredura, cinco redes, WPA2 em 802.11ac no canal 149 e duas consultas HTTPS vinculadas passaram. Uma rodada Speedtest Web Multi em Life Tecnologia (Marília), com rota e até sete conexões TCP comprovadas pela NCM865, mediu 49,65/120,02 Mbps e latências ociosa/download/upload de 14/40/18 ms. Ping ao modem apresentou mediana/P95 de 25/43 ms sob download, com 25/27 respostas, e 4/60 ms sob upload, com 28/28. Durante a coleta ETW da rodada inteira, 153.312 buffers foram validados. Houve 152.986 descritores elegíveis, 148.799 tentativas de entrega e todas enfileiradas no TAL. A diferença de 4.187 quadros se situa entre a elegibilidade do descritor e a tentativa de entrega. Em outro destino HTTPS, os dois fluxos agregados estimaram 68,58/109,77 Mbps e tiveram ping ao modem de 34/79 ms em download e 5/24 ms em upload. Tethering indisponível.

**v0.100.178 — contagem RX por motivo de descarte:** registra os três resultados negativos já existentes no caminho de recepção autorizado, sem alterar os critérios de encaminhamento ou a recuperação de buffers DMA. O objetivo é separar rejeições iniciais, divergências de chave e repetições entre quadros cujo descritor já era elegível. O evento contém só a categoria e a contagem por passagem. Build WDK, leitor ETW, assinatura, catálogo e 29 testes passaram. O Windows aceitou a seleção diferida e solicitou reinício.

**v0.100.178 — medição em hardware:** PnP 0 e hash correspondente ao pacote. Varredura encontrou cinco redes. A primeira conexão perdeu a rota durante o coletor. Uma reconexão ao perfil salvo restabeleceu WPA2 em 802.11ac no canal 149 e permitiu as sondas HTTPS vinculadas. Uma rodada Speedtest Web Multi em Life Tecnologia (Marília), com rota confirmada e até sete conexões TCP pela NCM865, mediu 34,29/123,30 Mbps e 14/24/15 ms. Ping ao modem sob download teve mediana/P95 de 29/67 ms e 15/15 respostas. Sob upload, 6/62 ms e 29/29 respostas. Uma rodada exploratória sem ETW mediu 33,74/127,86 Mbps e 23/23/18 ms. Essa rodada ficou fora do protocolo de aceitação porque não contou com coleta TCP simultânea.

O rastreio Web teve 145.398 buffers, 145.035 descritores elegíveis e 139.053 quadros enfileirados. Os 5.982 descartes restantes foram classificados como repetição, cerca de 4,1% dos elegíveis. Caíram na mesma categoria 2.079 de 63.891 descritores elegíveis na sonda HTTPS de download e 664 de 26.257 na de upload. As sondas estimaram 68,57/116,93 Mbps. Ping ao modem teve mediana/P95 de 16/65 ms e 17/17 respostas no download e 15/25 ms e 10/17 respostas no upload. Os contadores não identificam a origem das repetições nem estabelecem relação causal com a vazão. Sem tethering nesta sessão.

**v0.100.179 — comparação do teto de taxas VHT em RX:** anuncia MCS 0–7 para a recepção da estação e MCS 0–9 para transmissão, ambos em dois fluxos VHT80. A v0.100.169 já atingiu download acima de 150 Mbps em duas rodadas com o anúncio anterior de MCS 0–7, mas também havia outras diferenças entre as versões. O ensaio atual isola o anúncio RX para verificar se um teto mais conservador melhora a vazão nas condições do enlace. Build WDK, assinatura do SYS e do catálogo e 29 testes passaram. O Windows aceitou a seleção diferida com reinício pendente.

**v0.100.179 — resultados em hardware:** hash correspondente, PnP 0, cinco redes visíveis, WPA2 em 802.11ac no canal 149 e duas consultas HTTPS vinculadas. O Speedtest Web Multi em Life Tecnologia (Marília) falhou na etapa de latência. No servidor alternativo Internet Way (Marília), a rota e até sete conexões TCP estabeleceram a saída pela NCM865. A rodada mediu 15,60/172,85 Mbps e latências ociosa/download/upload de 20/20/252 ms. Sem tethering. A troca de servidor impede comparar diretamente essa rodada com a v0.100.178.

No mesmo método de sonda HTTPS usado na v0.100.178, o agregado estimou 61,02/108,62 Mbps. Ping ao gateway teve mediana/P95 de 4/17 ms em repouso (18/18), 11/60 ms em download (17/17) e 32/60 ms em upload (17/17). O ETW contou 1.477 repetições em 55.496 descritores elegíveis sob download e 638 em 21.630 sob upload. Nenhum outro motivo de descarte apareceu e todos os quadros restantes entraram no TAL. A redução do teto RX não demonstrou ganho de vazão. A alteração seguinte mantém o mesmo anúncio para testar o custo de processamento TX como variável separada.

**v0.100.180 — seleção direta da conclusão TX:** os cookies e tokens consecutivos do lote permitem calcular o índice candidato em tempo constante, incluindo a volta do cookie. O driver continua validando o retorno WBM e exige que a entrada do lote esteja pendente antes de liberar o buffer. O critério para confirmar o consumo do lote pelo TCL continua em vigor. Os testes cobrem volta, limites do lote e identificadores fora do intervalo. Build WDK, SYS e catálogo assinados e 29 testes passaram. O efeito no desempenho depende da próxima medição na placa.

**v0.100.180 — validação física e comparação com tethering:** hash do pacote correspondente, PnP 0, varredura com cinco redes, WPA2 em 802.11ac no canal 149 e duas consultas HTTPS vinculadas passaram. Na primeira rodada Web Multi em Life Tecnologia (Marília), sem tethering, a rota e sete conexões TCP confirmaram a NCM865. Resultado de 21,21/165,81 Mbps e 3/11/301 ms. O ping ao gateway sob upload teve mediana/P95 de 347/455 ms e 11/20 respostas. No download, foram 9/25 ms e 6/6 respostas. Dos 97.679 descritores elegíveis, 3.378 foram classificados como repetição e os 94.301 restantes entraram no TAL.

Com tethering ativo, a rodada pareada no mesmo servidor e modo mediu 50,97/165,51 Mbps e 3/11/241 ms na NCM865 e 338,78/318,01 Mbps e 5/94/156 ms no USB. Houve até oito conexões TCP pela NCM865 e sete pelo USB, com rota verificada e métricas IPv4 restauradas. Foram 15,0% da referência em download e 52,0% em upload. A triagem confirma a diferença de desempenho entre as interfaces neste computador. A associação do telefone ao mesmo AP foi assumida a partir da configuração relatada e não verificada nesta rodada. O relato do usuário de cerca de 30/160 Mbps é consistente com a faixa observada, mas não integrou a medição controlada.

Na sonda HTTPS vinculada à NCM865, o agregado estimou 77,63/118,19 Mbps. Ping ao gateway teve mediana/P95 de 2/32 ms em repouso (18/18), 8/62 ms em download (17/17) e 15/57 ms em upload (17/17). A latência sob upload dependeu da carga do ensaio. A v0.100.169 continua disponível localmente para repetir, nas condições atuais, o ensaio que anteriormente atingiu mais de 150 Mbps nos dois sentidos.

**v0.100.181 — alocação conjunta no TAL de recepção:** o pool NDIS passa a fornecer NBL, NB, MDL e área de dados juntos. O comprimento visível para o Windows é o do quadro. O TAL limpa a área antes de devolvê-la e o pool cuida da liberação conjunta. O teste TAL atualizado verifica comprimento, retorno pendente, limpeza e liberação em falha de mapeamento. Build WDK, assinatura do SYS e do catálogo e 29 testes passaram. O efeito na placa depende do próximo boot. [Documentação do pool NDIS](https://learn.microsoft.com/en-us/windows-hardware/drivers/ddi/nblapi/nf-nblapi-ndisallocatenetbufferlistpool)

**v0.100.181 — regressão reproduzida em hardware:** PnP 0, hash do pacote correspondente e varredura de seis redes. A configuração WPA2 não se completou de forma a manter a conexão e o coletor não obteve HTTPS. Uma reconexão com ETW reproduziu a desconexão. O evento `tal-receive-indicate` registrou `0x00010003` uma vez e `0xC000009A` duas vezes. O WLAN AutoConfig registrou falha com motivo `0x48005`. O status de recursos do TAL cobria alocação, layout e mapeamento, por isso a causa exata da falha em hardware ainda precisa de confirmação. O tethering USB continuou ativo e a triagem de velocidade da NCM865 ficou pendente.

**v0.100.182 — reinicialização de buffers RX do pool:** depois de validar a capacidade do primeiro MDL, o TAL define o MDL atual, os deslocamentos em zero e o comprimento do quadro. Um layout sem MDL suficiente retorna status distinto da falha de alocação ou mapeamento. O teste TAL simula um buffer recebido com posição de leitura residual e verifica a posição entregue ao Windows. Build WDK, assinaturas e 29 testes passaram. A recuperação em hardware ainda depende da medição no próximo boot. [Campos e deslocamentos de NET_BUFFER](https://learn.microsoft.com/en-us/windows-hardware/drivers/ddi/nbl/ns-nbl-net_buffer_data)

**v0.100.182 — WPA2 recuperado em hardware.** A placa passou em PnP, hash, varredura, WPA2 em 5 GHz e HTTPS vinculado. O usuário confirmou o mesmo Wi-Fi no telefone e relatou 138,79/167,70 Mbps e 4/8/115 ms na placa contra 333,69/304,32 Mbps e 4/97/61 ms no USB. Na triagem independente no mesmo servidor Life Tecnologia (Marília), em modo Multi e contextos separados, a placa atingiu 43,46/171,19 Mbps e 3/10/186 ms, contra 337,08/318,17 Mbps e 4/109/134 ms no USB. Foram 12,9% e 53,8% da referência. A rota e até sete conexões TCP confirmaram cada interface. As métricas IPv4 foram restauradas. A variação de download entre os ensaios segue sem causa estabelecida.

A sonda HTTPS pela placa estimou 70,45/118,38 Mbps. Ping ao gateway em repouso, download e upload teve mediana/P95 de 2/3, 21/70 e 22/60 ms, com 18/18, 17/17 e 17/17 respostas.

**v0.100.183 — distribuição da recepção por anel.** O novo evento agrega elegíveis e descartes por repetição por anel e passagem. A hipótese é que a drenagem de filas distintas possa influenciar a ordem observada. A evidência disponível ainda não confirma essa hipótese. Build WDK, leitor ETW, assinaturas e 29 testes passaram. O Windows solicitou reinício.

**v0.100.183 — medição por anel.** Hash correspondente, PnP 0, cinco redes, WPA2 em 802.11ac no canal 149 e duas consultas HTTPS passaram. A sonda vinculada estimou 69,11/122,16 Mbps. Ping ao gateway teve mediana/P95 de 2/4 ms em repouso (18/18), 17/63 ms no download (17/17) e 9/41 ms no upload (17/17). O anel 0 somou 50, 61.826 e 23.197 descritores elegíveis, com 1, 1.772 e 426 descartes por repetição, respectivamente. Os totais coincidiram com os demais contadores nas três fases. A ordem de drenagem entre anéis não explica os descartes nessas amostras.

Na triagem Web Multi em Life Tecnologia (Marília), NCM865 48,71/172,84 Mbps e 3/8/198 ms, USB 336,97/320,59 Mbps e 5/62/170 ms. A placa atingiu 14,5% do download e 53,9% do upload de referência. A rota e sete conexões TCP confirmaram cada interface em contextos separados. As métricas IPv4 foram restauradas. O mesmo ponto de acesso foi assumido conforme o relato anterior do usuário.

**v0.100.184 — janela PCIe compartilhada entre TX e RX.** Quando a janela REO já está selecionada, a atualização do cursor evita duas escritas e uma leitura redundantes. O driver continua conferindo o cursor antes e depois da escrita. Build WDK, assinaturas e 29 testes passaram. O Windows solicitou reinício. O impacto na vazão ainda depende do teste físico.

**v0.100.184 — primeira tentativa em hardware.** Versão e hash correspondentes ao pacote. O Windows detectou a NCM865 com Código 10. A abertura parou no estágio 3 com IPCR 0xC0000185, QMI na etapa 4 e três respostas. O reinício do dispositivo e a desativação por oito segundos seguida de reativação reproduziram o mesmo estado. A falha antecede o processamento RX alterado. Tethering ativo. Varredura, WPA2, HTTPS e desempenho pela placa ficaram pendentes para o reinício do Windows com o mesmo pacote.

**v0.100.184 e controle v0.100.169.** Após o reinício, hash correto e PnP 0, mas varredura rejeitada com 0xC00000A3. Reiniciar o dispositivo recuperou cinco redes, WPA2 em 802.11ac canal 149 e duas consultas HTTPS vinculadas. A sonda HTTPS estimou 63,94/120,32 Mbps. Ping ao gateway em repouso, download e upload teve mediana/P95 de 2/12, 21/56 e 18/78 ms, com 18/18, 17/17 e 17/17 respostas.

Speedtest Web Multi em Life Tecnologia (Marília) mediu 94,01/173,97 Mbps e 3/8/263 ms na placa e 328,50/233,19 Mbps e 5/32/165 ms no USB. Razões de 28,6% e 74,6%. A referência usa o mesmo Wi-Fi conforme relato do usuário. A v0.100.169 assinada foi carregada para controle, com firmware e base regulatória idênticos, hash confirmado, PnP 0, varredura, WPA2 no mesmo canal e HTTPS. Mediu 79,69/175,98 Mbps e 3/7/320 ms. Rotas verificadas e até sete, sete e oito conexões TCP confirmadas, respectivamente. Métricas IPv4 restauradas. Uma rodada por configuração. O resultado histórico acima de 150 Mbps de download não se repetiu.

**v0.100.185 — lote TX de 48 quadros.** O ensaio amplia de 40 para 48 o limite com anel de 64 entradas e dimensionamento da área DMA pelo número de slots. O objetivo é medir se o ganho anterior com lotes maiores continua e qual o custo na latência. O teste de distância cobre o limite e o excedente com volta do cursor. Build WDK, assinaturas e 29 testes passaram. O Windows solicitou reinício.

**v0.100.185 — lotes de 48 em hardware.** Hash correspondente, PnP 0 e varredura de cinco redes. A primeira conexão caiu durante o HTTPS. A reconexão ao perfil salvo recuperou WPA2 em 802.11ac no canal 149 e duas consultas HTTPS vinculadas. Speedtest Web Multi em Life Tecnologia (Marília) registrou 48,60/195,79 Mbps e 3/9/204 ms na placa, contra 339,71/276,60 Mbps e 4/103/144 ms no USB. Razões de 14,3% e 70,8%. Uma rodada por interface, mesmo Wi-Fi conforme relato anterior, rotas e sete conexões TCP confirmadas em cada uma, métricas restauradas. O upload subiu frente à rodada anterior, mas o download caiu.

A sonda HTTPS estimou 54,89/118,78 Mbps. Ping ao gateway em repouso, download e upload teve mediana/P95 de 2/4, 33/83 e 7/85 ms, com 18/18, 17/17 e 17/17 respostas. Sob download, 198 de 1.296 passagens TX atingiram 48 quadros. Sob upload, 1.846 de 2.598 atingiram o limite (71,1%).

**v0.100.186 — ensaio de 56 quadros.** A maioria das passagens TX sob upload HTTPS atingiu o limite anterior. O novo lote usa até 56 das 64 entradas e o teste cobre o limite e o excedente na volta do cursor. Build WDK, assinaturas e 29 testes passaram. O Windows solicitou reinício. A vazão e a latência ainda dependem da placa.

**v0.100.186 — lotes de 56 em hardware.** Hash correspondente, PnP 0, quatro redes, WPA2 em 802.11ac no canal 149 e duas consultas HTTPS vinculadas na primeira tentativa. Speedtest Web Multi em Life Tecnologia (Marília) mediu 34,08/211,26 Mbps e 3/11/241 ms na placa, contra 331,19/269,42 Mbps e 5/103/136 ms no USB. Razões de 10,3% e 78,4%. Uma rodada por interface em contextos separados, mesmo Wi-Fi conforme relato anterior, rotas e sete conexões TCP confirmadas em cada uma, métricas restauradas. Frente à rodada de 48 quadros, subiram o upload e a latência sob upload, enquanto o download caiu. A variação entre rodadas limita a atribuição ao lote.

A sonda HTTPS estimou 50,10/115,66 Mbps. Ping ao gateway em repouso, download e upload teve mediana/P95 das respostas de 2/12, 27/81 e 4,5/10 ms, com 18/18, 17/17 e 10/17 respostas. Sob download, 142 de 1.370 passagens TX atingiram 56 quadros. Sob upload, 1.515 de 2.225 atingiram o limite. Reavaliar as perdas de ping antes de escolher o limite definitivo.

**v0.100.187 — cópia em bloco na recepção.** O caminho de dados usa memmove para copiar a carga útil após conferir os limites. O lote TX continua em 56 para isolar a mudança RX. Build WDK, assinaturas e 29 testes passaram. O Windows solicitou reinício. O efeito no desempenho depende da validação na placa.

**v0.100.187 — cópia em bloco em hardware.** Hash correspondente, PnP 0, cinco redes, WPA2 em 802.11ac no canal 149 e duas consultas HTTPS vinculadas na primeira tentativa. Speedtest Web Multi em Life Tecnologia (Marília) mediu 48,83/215,75 Mbps e 3/10/243 ms na placa e 336,16/320,85 Mbps e 4/113/150 ms no USB. Razões de 14,5% e 67,2%. Uma rodada por interface em contextos separados, mesmo Wi-Fi conforme relato anterior, rotas e sete conexões TCP confirmadas em cada uma, métricas restauradas. A variação entre rodadas impede concluir que a cópia em bloco explica a subida do download.

A sonda HTTPS estimou 56,43/115,77 Mbps. Ping ao gateway em repouso, download e upload teve mediana/P95 de 2/4, 8/84 e 10/85 ms, com 18/18, 17/17 e 17/17 respostas. As perdas da v0.100.186 não se repetiram nesta amostra. Mantidos 56 quadros para isolar o efeito da espera durante a recepção.

**v0.100.188 — nova consulta após recepção parcial.** Durante a espera por conclusões TX em lote, uma passagem com dados RX abaixo do limite permite consultar imediatamente as conclusões mais uma vez antes da espera temporizada. O prazo do lote e a verificação de parada continuam ativos. Build WDK, assinaturas e 29 testes passaram. O Windows solicitou reinício. O efeito sobre a vazão e o custo de CPU dependem da medição física.

**v0.100.188 — consulta adicional em hardware.** Hash correspondente, PnP 0, quatro redes, WPA2 em 802.11ac no canal 149 e duas consultas HTTPS vinculadas. Speedtest Web Multi em Life Tecnologia (Marília) mediu 33,18/213,27 Mbps e 3/12/214 ms na placa e 337,55/322,02 Mbps e 4/108/168 ms no USB. Razões de 9,8% e 66,2%. Uma rodada por interface em contextos separados, mesmo Wi-Fi conforme relato anterior, rotas e sete conexões TCP confirmadas em cada uma, métricas restauradas.

A sonda HTTPS estimou 47,92/135,12 Mbps. Ping ao gateway em repouso, download e upload teve mediana/P95 de 2/5, 44/84 e 20/77 ms, com 18/18, 17/17 e 17/17 respostas. A CPU do processo System equivaleu a 1,3%, 2,7% e 4,1% de um núcleo nessas fases. A métrica inclui outras atividades do sistema e falta uma medição equivalente da v0.100.187.

**v0.100.189 — restauração do teto local VHT80.** A limitação de recepção a MCS 0–7 introduzida na v0.100.179 não demonstrou ganho consistente. A estação volta a anunciar MCS 0–9 nos dois fluxos em ambas as direções. O mapa cadastrado no firmware descreve o ponto de acesso e a diferença entre os mapas não estabelece erro. Build WDK, assinaturas e 29 testes passaram. O Windows solicitou reinício. O efeito no desempenho depende do ensaio em hardware.

**v0.100.189 — VHT80 MCS 0–9 com 56 quadros.** Hash correspondente, PnP 0, cinco redes, WPA2 em 802.11ac no canal 149 e duas consultas HTTPS vinculadas. Speedtest Web Multi em Life Tecnologia (Marília) mediu 66,73/216,99 Mbps e 3/10/244 ms na placa e 335,77/322,01 Mbps e 5/113/181 ms no USB. Razões de 19,9% e 67,4%. Uma rodada por interface em contextos separados, mesmo Wi-Fi conforme relato anterior, rotas e sete conexões TCP confirmadas em cada uma, métricas restauradas. A variação do download impede atribuir a melhora ao anúncio MCS.

A sonda HTTPS estimou 49,22/126,38 Mbps. Ping ao gateway em repouso, download e upload teve mediana/P95 de 2/4, 34/115 e 15/49 ms, com 18/18, 17/17 e 17/17 respostas. O ETW registrou 646 descartes por repetição de 45.721 elegíveis no download e 693 de 24.943 no upload. Todos os demais entraram na fila TAL. A aceitação posterior pelo WDI requer medição.

**v0.100.190 — resultado da indicação WDI.** O evento station-rx-indication registra o status do TAL após a tentativa de indicação e a contagem de quadros aceitos reportada pelo TAL. A métrica não comprova entrega ao aplicativo. Build WDK, leitor ETW, assinaturas e 29 testes passaram. O Windows solicitou reinício.

**v0.100.190 — aceitação dos lotes.** Hash correspondente, PnP 0, cinco redes, WPA2 em 802.11ac no canal 149 e duas consultas HTTPS vinculadas. Speedtest Web Multi em Life Tecnologia (Marília) mediu 48,53/206,26 Mbps e 3/11/226 ms na placa e 336,67/320,56 Mbps e 4/105/167 ms no USB. Razões de 14,4% e 64,3%. Uma rodada por interface em contextos separados, mesmo Wi-Fi conforme relato anterior, rotas e sete conexões TCP confirmadas em cada uma, métricas restauradas.

A sonda HTTPS estimou 40,80/115,27 Mbps. Ping ao gateway em repouso, download e upload teve mediana/P95 de 2/4, 20/85 e 16/38 ms, com 18/18, 17/17 e 17/17 respostas. Enfileirados e aceitos coincidiram nas três fases (32, 42.104 e 22.497). Houve 1, 197 e 134 indicações com status 0x00010003 e zero aceitos, compatíveis com fila vazia. O ETW registrou 1.480 descartes por repetição em download e 586 em upload, antes da fila.

**v0.100.191 — contagem do indicador Retry na recepção.** Os contadores separam os quadros com o bit Retry entre descartes por repetição e tentativas de entrega ao TAL. O teste RX verifica a preservação do bit. O indicador isolado não determina a origem das perdas. Build WDK, leitor ETW, assinaturas e 29 testes passaram. O Windows solicitou reinício.

**v0.100.191 — medição do indicador Retry.** Hash correspondente, PnP 0, cinco redes, WPA2 em 802.11ac no canal 149 e duas consultas HTTPS vinculadas. Speedtest Web Multi em Life Tecnologia (Marília) mediu 56,13/214,87 Mbps e 3/8/229 ms na placa e 337,93/322,46 Mbps e 5/130/148 ms no USB. Razões de 16,6% e 66,6%. Uma rodada por interface em contextos separados, mesmo Wi-Fi conforme relato anterior, rotas e sete conexões TCP confirmadas em cada uma, métricas restauradas.

A sonda HTTPS estimou 55,48/121,80 Mbps. Ping ao gateway em repouso, download e upload teve mediana/P95 de 2/3, 36/77 e 16/69 ms, com 18/18, 17/17 e 17/17 respostas. Todos os descartes por repetição tinham Retry (4, 1.202 e 652). Entre as tentativas de entrega, Retry apareceu em 23/315, 353/51.160 e 631/22.409. Todas entraram no TAL. A marca de retransmissão por si só não explica a baixa vazão.

**v0.100.192 — intervalo de guarda normal na recepção VHT80.** A estação deixa de anunciar SGI80 para receber dados. A capacidade do AP para o sentido de upload continua cadastrada. O ensaio mede se o intervalo maior reduz a proporção de retransmissões e melhora a vazão efetiva de download. Build WDK, assinaturas e 29 testes passaram. O Windows solicitou reinício.

**v0.100.192 — triagem sem SGI80 local.** PnP 0, binário conferido, varredura com uma rede, WPA2 em 5 GHz 802.11ac canal 149 e duas verificações HTTPS vinculadas. Speedtest Web Multi Life Tecnologia (Marília), uma rodada por interface em contextos separados, mesmo Wi-Fi segundo relato anterior, rota e sete conexões TCP confirmadas em cada interface, métricas restauradas. Placa 66,95/209,62 Mbps e 3/10/275 ms contra USB 337,85/319,74 Mbps e 5/116/119 ms (19,8% e 65,6%).

HTTPS 45,26/120,69 Mbps. Gateway em repouso, download e upload com mediana/P95 de 2/4, 48/99 e 3/7 ms entre respostas, perdas 0/18, 0/17 e 8/17. Retry em todos os descartes por repetição (1, 1.041 e 379) e em 8/154, 1.120/41.860 e 768/22.409 entregas ao TAL. No download a fração combinada passou de 2,97% para 5,04%. Uma rodada não estabelece causalidade.

**v0.100.193 — recepção LDPC em VHT80.** Restaura SGI80 e permite anunciar RX LDPC conforme capacidade local do firmware. O início do vdev já solicita recepção LDPC. O bit 0x10 coincide em [WMI ath12k](https://github.com/torvalds/linux/blob/master/drivers/net/wireless/ath/ath12k/wmi.h) e [VHT](https://github.com/torvalds/linux/blob/master/include/linux/ieee80211-vht.h). A hipótese é reduzir retransmissões de download. O anúncio não comprova uso pelo AP. Testados os bits combinados e a rejeição de bit fora da máscara. Build WDK, assinaturas SYS/CAT e 29 testes passaram. Windows solicitou reinício.

**v0.100.193 — LDPC RX local.** Hash correspondente, PnP 0, uma rede visível, WPA2 em 5 GHz 802.11ac canal 149 e duas verificações HTTPS vinculadas. Speedtest Web Multi Life Tecnologia (Marília), contextos separados alternados, rota e 7–8 conexões TCP confirmadas por rodada, métricas restauradas. Mesmo Wi-Fi conforme relato anterior. Descartadas duas tentativas USB incompletas.

- NCM865 (Mbps e ms) 313,33/212,84 3/20/219, 237,11/189,76 3/13/18, 123,56/207,98 4/8/157.
- USB 331,44/298,99 5/96/138, 334,17/318,77 5/39/73, 337,42/321,24 4/77/159.
- Medianas NCM865 237,11/207,98 e 3/13/157, USB 334,17/318,77 e 5/77/138. Razões 71,0% e 65,2%. A queda entre rodadas não permite atribuir o pico ao LDPC.

HTTPS 49,26/133,76 Mbps. Gateway mediana/P95 2/11, 27/64 e 6/63 ms, respostas 18/18, 17/17 e 17/17. Retry em todos os descartes por repetição (4, 501 e 402) e em 21/647, 819/43.580 e 779/24.075 entregas. Download combinado 2,99%, semelhante aos 2,97% da v191.

**v0.100.194 — LDPC para o envio ao AP.** Conserva o anúncio local da v193. Em VHT80 exige indicação de recepção LDPC do AP tanto em HT válido com WMM como em VHT para configurar o bit HT e WMI_PEER_LDPC. Referências ath12k [HT](https://github.com/torvalds/linux/blob/master/drivers/net/wireless/ath/ath12k/mac.c), [flag](https://github.com/torvalds/linux/blob/master/drivers/net/wireless/ath/ath12k/wmi.h) e [serialização](https://github.com/torvalds/linux/blob/master/drivers/net/wireless/ath/ath12k/wmi.c). Testes de leitura e serialização com bits isolados e combinados, suíte de 29 testes, build WDK e assinaturas SYS/CAT passaram. Windows solicitou reinício. Uso efetivo e ganho ainda não comprovados.

**v0.100.194 — triagem LDPC do AP.** Hash conferido, PnP 0, uma rede visível, 5 GHz 802.11ac canal 149, WPA2 e duas verificações HTTPS vinculadas. Speedtest Web Multi Life Tecnologia (Marília), contextos separados, rotas e sete conexões TCP por rodada verificadas, métricas restauradas. Mesmo Wi-Fi conforme relato anterior. NCM865 106,84/212,37 Mbps e 3/8/251 ms, USB 335,45/321,03 Mbps e 4/98/155 ms (31,8% e 66,2%). Nova rodada da placa 152,30/213,58 e 3/9/187 (45,4% e 66,5%). Sem confirmação de uso efetivo do LDPC pelo firmware.

HTTPS 66,69/123,41 Mbps. Gateway mediana/P95 de 2/3, 20/57 e 14/56 ms, respostas 18/18, 15/17 e 17/17. Retry em todos os descartes por repetição (2, 234 e 332) e em 15/179, 844/59.849 e 698/24.485 entregas. Durante upload, 1.511 de 2.423 eventos station-tx-service atingiram 56 quadros, com mediana de 2.644 µs, P95 de 4.104 µs e 22 acima de 50 ms entre os lotes cheios.

**v0.100.195 — lotes TX de até 63 quadros.** Mantém uma entrada livre no anel de 64 para distinguir cursores iguais de um anel cheio. A área DMA continua dimensionada pelo número de slots, sem mudança na drenagem ou liberação. Testada a volta do cursor com distância 63, rejeição com limite 62 e distância nula. Build WDK, assinaturas SYS/CAT e 29 testes passaram. Windows solicitou reinício. Ganho e custo em latência ainda pendentes de medição.

**v0.100.195 — lotes de 63 em hardware.** PnP 0, hash correspondente, uma rede, WPA2 em 5 GHz 802.11ac canal 149 e duas verificações HTTPS vinculadas. Speedtest Web Multi Life Tecnologia (Marília), contextos separados, mesmo Wi-Fi conforme relato anterior, rotas e sete conexões TCP verificadas por rodada, métricas restauradas. NCM865 287,94/230,12 Mbps e 3/19/211 ms, USB 335,47/321,31 Mbps e 4/109/164 ms. Razões 85,8% e 71,6%. Upload acima dos 212–214 Mbps da v194 nesta triagem.

Primeira série descartada por timeout HTTPS de download e tráfego em repouso. Repetição 58,12/107,39 Mbps. Gateway mediana/P95 de 2/9, 45/97 e 29/109 ms, respostas 18/18, 17/17 e 17/17. Upload com 1.157 lotes cheios em 1.931 eventos, mediana/P95 2.751/4.708 µs, 32 acima de 50 ms contra 22/1.511 cheios da v194. Download com 154 cheios em 1.026 eventos, mediana/P95 2.269/136.620 µs, 56 acima de 50 ms. A duração total não distingue espera inicial de atraso nas últimas conclusões.

**v0.100.196 — tempo até primeira conclusão TX e drenagem.** Para lotes drenados com sucesso, station-tx-drain informa em µs o intervalo da publicação até observar conclusões com TCL consumido (status) e daí até processar a última (detail). Inclui atrasos de consulta pelo host. Não mede diretamente tempo no rádio. Mantidos os limites, esperas e regras de DMA. Build WDK, assinaturas SYS/CAT e 29 testes passaram. Leitor compilado com /W4 /WX recuperou 1.931 eventos station-tx-service da captura de upload v195. Windows solicitou reinício. Falta validar o novo evento em hardware.

**v0.100.196 — tempos TX.** Hash conferido, PnP 0, uma rede, WPA2 em 5 GHz 802.11ac canal 149 e duas consultas HTTPS vinculadas. Speedtest Web Multi Life Tecnologia (Marília), contextos separados, mesmo Wi-Fi conforme relato anterior, rotas e sete conexões TCP verificadas por rodada, métricas restauradas. NCM865 54,58/232,78 Mbps e 3/12/182 ms, USB 338,06/319,98 Mbps e 4/113/186 ms. Razões 16,1% e 72,7%.

HTTPS 43,24/121,07 Mbps. Gateway mediana/P95 de 2/4, 28/101 e 17,5/47 ms, respostas 18/18, 17/17 e 16/17. Download com 837 drenagens em 962 passagens, upload 2.109 em 2.196. Nenhuma das 73 e 22 passagens acima de 50 ms teve station-tx-drain associado. Nos lotes de 63 com drenagem, medianas até primeira conclusão e restante de 1.985,5/1 µs e 2.678/2 µs respectivamente. O contador de envios por passagem inclui envios individuais consecutivos. Portanto 63 envios na v195 não comprovavam um lote DMA. O caminho individual pode continuar por 63 envios mesmo quando a fila cresce após o primeiro.

**v0.100.197 — retorno ao lote quando a fila cresce.** Após um envio individual, se há pelo menos dois quadros autorizados pendentes e a janela continua aberta, o TAL devolve o controle ao worker para nova seleção do caminho em lote. Preservados cancelamento, autenticação e tratamento de falha DMA. Teste com três quadros já na fila verifica um envio individual e dois em lote na ordem, seguido de cancelamento de fila cheia. Corrigido aviso de tipos no teste. Build WDK, assinaturas SYS/CAT e 29 testes passaram. Windows solicitou reinício. Falta medir o efeito na placa.

**v0.100.197 — transição ao lote em hardware.** PnP 0, hash conferido, uma rede visível, WPA2 em 5 GHz 802.11ac canal 149 e duas consultas HTTPS vinculadas. Speedtest Web Multi Life Tecnologia (Marília), contextos separados, mesmo Wi-Fi conforme relato anterior, rotas e sete conexões TCP confirmadas por rodada, métricas restauradas. NCM865 214,72/223,28 Mbps e 3/7/228 ms, USB 335,85/320,67 Mbps e 4/89/153 ms. Razões 63,9% e 69,6%.

HTTPS 208,69/168,02 Mbps. Gateway mediana/P95 em ms 2/3, 2/4 e 19/54, respostas 18/18, 8/17 e 17/17. Repetição 192,96/162,70 Mbps, 2/4, 3/25 e 7/40 ms, respostas 18/18, 17/17 e 17/17. Em ambas as séries, zero passagens TX acima de 50 ms com ou sem drenagem e zero esperas de fila acima de 50 ms. Na primeira série de upload, 2.079 lotes de 63 tiveram medianas de 2.586 µs até a primeira conclusão observada e 2 µs daí ao fim. Em 2.014 deles a primeira observação levou mais de 1.500 µs.

**v0.100.198 — consulta curta antes da primeira conclusão TX.** Em lote cheio ainda sem conclusões processadas, testa uma janela única de consulta dos cursores DMA entre 1,5 e 2,6 ms após publicação, limitada a 200 µs ou 4.096 iterações. Verifica parada e remoção e retorna ao laço normal para validar as conclusões. Sem mudanças na liberação de DMA. Hipótese de evitar uma espera pelo temporizador quando a conclusão está próxima. Testes dos limites da janela, build WDK, assinaturas SYS/CAT e 29 testes passaram. Windows solicitou reinício. Efeito sobre CPU, vazão e latência ainda desconhecido.

**v0.100.198 — consulta ativa em hardware.** PnP 0, hash conferido, uma rede visível, WPA2 em 5 GHz 802.11ac canal 149 e duas consultas HTTPS vinculadas. Speedtest Web Multi Life Tecnologia (Marília), contextos separados, mesmo Wi-Fi conforme relato anterior, rotas e sete conexões TCP confirmadas por rodada, métricas restauradas. NCM865 173,33/230,34 Mbps e 3/5/178 ms, USB 335,10/320,88 Mbps e 4/108/171 ms. Razões 51,7% e 71,8%.

HTTPS 201,59/175,94 Mbps. Gateway mediana/P95 de 2/6, 11/45 e 15/53 ms, respostas 18/18, 17/17 e 17/17. CPU do processo System em equivalentes de um núcleo 3,64%, 4,52% e 9,19%, sem isolamento do driver ou referência da v197. Nenhuma passagem ou espera de fila TX acima de 50 ms. Em 2.073 lotes cheios no upload, medianas de 2.673/2 µs até primeira conclusão e restante contra 2.586/2 na v197. Variação de vazão insuficiente para atribuir ganho à consulta. Retirar a espera ativa.

**v0.100.199 — HT20 SGI no cadastro do AP em VHT80.** Retirada a consulta ativa da v198. O driver agora consulta o campo HT de 5 GHz do MAC/PHY em VHT80 e permite o sinalizador de intervalo curto no controle de taxa quando firmware local e AP indicam HT20 SGI. Não altera o anúncio de recepção VHT80 nem presume ganho de taxa. Referências [campos WMI](https://github.com/torvalds/linux/blob/master/drivers/net/wireless/ath/ath12k/wmi.h) e [controle de taxa ath12k](https://github.com/torvalds/linux/blob/master/drivers/net/wireless/ath/ath12k/mac.c). Testada separação de bandas, ausência de suporte e campo ausente. Build WDK, assinaturas SYS/CAT e 29 testes passaram. Windows solicitou reinício. Falta verificar o evento e medir em hardware.

**v0.100.199 — controle de taxa em 5 GHz.** PnP 0, hash conferido, uma rede visível, WPA2 em 802.11ac canal 149 e duas consultas HTTPS vinculadas. ETW confirmou HT20 SGI 1/1, VHT SGI80 3/1 e mapas 0xfffa nos dois sentidos. Isso confirma cadastro, sem medir o intervalo usado no rádio. Speedtest Web Multi Life Tecnologia (Marília), contextos separados, mesmo Wi-Fi conforme relato anterior, rotas e sete conexões TCP confirmadas por rodada, métricas restauradas. Descartada tentativa USB por timeout. NCM865 208,48/228,09 Mbps e 3/6/223 ms, USB 337,90/319,53 Mbps e 4/97/173 ms. Razões 61,7% e 71,4%.

HTTPS 235,35/165,64 Mbps. Gateway mediana/P95 de 2/3, 3/30 e 15/47 ms, respostas 18/18, 17/17 e 17/17. CPU de System em equivalentes de um núcleo 0,83%, 9,95% e 7,21%. Sem passagens ou esperas TX acima de 50 ms. No upload 2.050 lotes cheios em 2.653 drenagens, medianas até primeira conclusão e restante 2.591/2 µs, similares à v197.

**v0.100.200 — lotes TX de 80.** TCL e WBM de conclusão passam a 128 entradas de 32 bytes, ocupando os 4 KiB reservados antes de cada ponteiro. O lote deixa 48 entradas livres. Metadados de preparação saíram da pilha para a memória não paginável do worker. Dimensionamento DMA segue o limite de quadros, sem alterar drenagem ou liberação. Testes cobrem passagem pelo limite antigo, volta no novo anel, distância 80 e rejeição de 81. Build WDK, assinaturas SYS/CAT e 29 testes passaram. Windows solicitou reinício. Falta validar em hardware.

**v0.100.200 — lotes de 80 em hardware.** PnP 0, hash conferido, uma rede visível, WPA2 em 5 GHz 802.11ac canal 149 e duas consultas HTTPS vinculadas. Speedtest Web Multi Life Tecnologia (Marília), contextos separados, mesmo Wi-Fi conforme relato anterior, rotas e sete conexões TCP confirmadas por rodada, métricas restauradas. NCM865 205,73/247,81 Mbps e 3/6/179 ms, USB 339,42/321,65 Mbps e 11/105/157 ms. Razões 60,6% e 77,0%. Upload Web acima da v199 nesta rodada.

HTTPS 219,57/164,72 Mbps. Gateway mediana/P95 de 2/4, 5/18 e 7/48 ms, respostas 18/18, 17/17 e 17/17. Sem passagens ou esperas TX acima de 50 ms. No upload 1.643 lotes cheios em 2.685 drenagens, medianas até primeira conclusão e restante 3.021/2 µs contra 2.591/2 na v199. Não houve ganho de upload na sonda HTTPS.

**v0.100.201 — lotes TX de 112.** Mantém os anéis de 128 entradas com 16 livres no lote máximo. Área DMA dimensionada pelo limite de quadros, sem alteração da drenagem ou liberação. Testes cobrem volta dos cursores e dos cookies de conclusão, último índice válido e primeiro excedente. Build WDK, assinaturas SYS/CAT e 29 testes passaram. Windows solicitou reinício. Falta medir em hardware.

**v0.100.201 — lotes de 112 em hardware.** PnP 0, hash conferido, cinco redes, WPA2 em 5 GHz 802.11ac canal 149 e duas consultas HTTPS vinculadas. Speedtest Web Multi Life Tecnologia (Marília) em contextos separados. Mesma rede conforme relato anterior. Rotas e sete conexões TCP confirmadas por rodada, com métricas restauradas. NCM865 159,29/303,48 Mbps e 3/6/217 ms, USB 333,44/317,92 Mbps e 5/104/164 ms. Segunda rodada da placa 184,25/305,28 Mbps e 3/6/216 ms. Upload acima de 300 Mbps nas duas amostras. Download e latência sob upload ainda abaixo do critério de aprovação.

Sonda inicial HTTPS de 4,34/85,07 Mbps, gateway com mediana/P95 de 2/3, 2/4 e 2/38 ms e respostas 18/18, 17/17 e 17/17. No upload, 559 dos 1.164 lotes chegaram a 112 quadros, com medianas de 3.417/4 µs até primeira conclusão e restante. A repetição do download atingiu 211,73 Mbps e 12/36 ms com 17/17 respostas. Duas repetições do upload HTTPS expiraram durante a conexão. As capturas não mostraram passagens nem esperas na fila TX acima de 50 ms. O download HTTPS válido atingiu o limite de 64 entradas em 3 de 14.625 passagens, sem indicação de saturação frequente desse limite.

**v0.100.202 — agregado VHT de recepção.** Testa teto de expoente A-MPDU 4 (131.071 bytes) com LDPC, SGI80 e lotes TX de 112 quadros. O firmware continua limitando o valor anunciado. O teto 4 já foi ensaiado na v174 com outra configuração do driver. O teste cobre a codificação conjunta com LDPC e SGI80 e a rejeição do expoente 5. Build WDK, catálogo, binário assinado e 29 testes passaram. O Windows solicitou reinício. A validação em hardware aguarda o encerramento normal dos processos Ghidra MCP. [Campo VHT A-MPDU](https://github.com/torvalds/linux/blob/master/include/linux/ieee80211-vht.h)

**Preservação da v0.100.201.** O hash do binário associado ao serviço coincide com o pacote local da v201. Medição manual de 279,82/330,79 Mbps e 3/8/62 ms registrada em tests/SPEEDTEST_RESULTS.md. Essa rodada complementa a triagem anterior. A tag identifica a revisão que produziu a versão e o ZIP privado contém os sete arquivos do pacote conferidos por hash. O Windows está com TESTSIGNING ativo e a verificação de política de kernel do catálogo falhou por ausência de cadeia até uma raiz Microsoft. A instalação fora do modo de teste depende da assinatura Microsoft. O PnPUtil fica encarregado de instalar o pacote após a assinatura. A publicação de binários depende das permissões dos componentes incluídos.
