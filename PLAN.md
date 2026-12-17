Verificar os arquivos do driver Qualcomm NCM865 para Windows 11 na pasta [do pacote original](<Qualcomm NCM865 WIFI Drivers_3.1.0.1430/>). O código do port para Windows 10 fica em [`src/`](src/). Usar as ferramentas MCP e as skills de engenharia reversa quando necessário.

Objetivo: Fazer a portabilidade do driver para Windows 10, totalmente funcional, listando e conectando nas redes Wi-Fi disponíveis.

Lista de subtarefas:

- [x] Detectar o dispositivo NCM865 no Windows 10.
- [x] Ativar o dispositivo no Windows 10, sem falhas ou erros.
- [x] Listar redes Wi-Fi disponíveis.
- [x] Conectar em uma rede Wi-fi disponível.
- [x] Acessar a internet através da rede Wi-Fi conectada.
- [ ] Otimizar a velocidade e latência da conexão. Esperado: Download/Upload em 300Mbps, Latências (Idle/Download/Upload) abaixo de 100.
