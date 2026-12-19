# Qualcomm NCM865 no Windows 10

Port experimental do driver Wi-Fi **Qualcomm FastConnect 7800 / NCM865** para **Windows 10 x64, build 19045**, usando a interface de driver WDI. O projeto reúne o código do miniport, as ferramentas de diagnóstico e os testes usados para verificar inicialização, associação, conectividade e desempenho.

## Estado do port

A **v0.100.152** é a última versão com validação em hardware registrada em [PORT.md](PORT.md). Nessa rodada, o adaptador iniciou com PnP 0, listou redes, associou em **802.11n a 2,4 GHz com WPA2-CCMP** e completou duas consultas HTTPS pela própria NCM865. O Windows reconheceu a capacidade 802.11ac. O bloco de 80 MHz em 5 GHz observado naquela rede foi classificado como restrito pelas regras do firmware, e a conexão usou a alternativa de 2,4 GHz.

O código atual identifica a **v0.100.153** no [INF](src/wdi/ncm865-diag.inf) e acrescenta diagnóstico da restrição de canal. A versão do código-fonte, o pacote instalado e a versão validada em hardware podem ser diferentes. O topo de [PORT.md](PORT.md) registra o estado de cada etapa, e [PLAN.md](PLAN.md) acompanha os critérios de conclusão.

### Desempenho

Os resultados de Speedtest em [SPEEDTEST_RESULTS.md](tests/SPEEDTEST_RESULTS.md) distinguem o Wi-Fi direto da referência por tethering USB. Na medição manual da v0.100.201, a placa atingiu 279,82/330,79 Mbps e registrou 3/8/62 ms de latência. A medição individual complementa a comparação em [METRICS.md](METRICS.md).

| Medição | Download | Upload | Latência ociosa | Sob download | Sob upload |
| --- | ---: | ---: | ---: | ---: | ---: |
| Tethering USB de referência | 337,43 Mbps | 316,11 Mbps | 5 ms | 87 ms | 64 ms |
| NCM865, primeira medição | 0,93 Mbps | 0,27 Mbps | 1.409 ms | 2.191 ms | 4.111 ms |
| NCM865, medição mais recente | 32,97 Mbps | 28,86 Mbps | 4 ms | 9 ms | 355 ms |

A meta é **300 Mbps ou mais nos dois sentidos** e **menos de 100 ms nas três latências**, com medição pela NCM865 em condições comparáveis à referência. As sondas HTTPS curtas registradas em [PORT.md](PORT.md) ajudam a comparar versões do driver e usam uma metodologia própria.

## Estrutura do workspace

| Caminho | Conteúdo |
| --- | --- |
| [`src/`](src/) | Código C, scripts de build e empacotamento, testes unitários e licença do port. |
| [`src/wdi/`](src/wdi/) | Miniport WDI e INF do pacote de teste. |
| [`src/tools/`](src/tools/) | Leitores de rastreio, sondas de conectividade e ferramentas de validação. |
| [`src/tests/`](src/tests/) | Stubs usados em testes sem o driver carregado. |
| [`tests/`](tests/) | Evidências de teste revisadas para versionamento. |
| [Pacote original do Windows 11](<Qualcomm NCM865 WIFI Drivers_3.1.0.1430/>) | Arquivos do fornecedor usados como referência e como origem de arquivos necessários ao empacotamento. |
| [`PLAN.md`](PLAN.md) e [`PORT.md`](PORT.md) | Plano de trabalho, estado atual e histórico técnico. |
| [`.scripts/`](.scripts/) | Automação local de desenvolvimento. |

### Organização do driver

- **Inicialização e transporte.** Os módulos PCI, BHI/BHIe e MHI em `src/` localizam o adaptador, carregam o firmware e gerenciam recursos DMA. O código QMI/WMI acompanha a inicialização e a configuração do rádio.
- **Wi-Fi e Windows.** `src/wdi/`, `src/wdiconnect.c` e os módulos de associação conectam as tarefas do Windows à varredura, à seleção de canal e ao estado da estação. O firmware fornece as regras aplicadas à seleção de frequência e largura.
- **Caminho de dados.** `src/tal.c`, `src/dpplan.c` e `src/rxplan.c` tratam filas, descritores e conclusões de transmissão e recepção.

## Compilar e testar

O build usa **MSVC x64** e **Windows SDK/WDK 10.0.19041.0**. O script localiza o Visual Studio ou Build Tools com `vswhere.exe`. Os testes Python também precisam de Python 3 no `PATH`.

Para compilar a partir da raiz do workspace:

```powershell
.\src\build.cmd
```

O binário é gerado em `src/build/ncm865-diag.sys`. A compilação pode ser validada sem instalar o driver ou reiniciar o Windows.

Para executar a suíte disponível nesta cópia:

```powershell
Push-Location .\src
try {
    foreach ($test in Get-ChildItem -File -Filter 'test-*.cmd') {
        & $test.FullName
        if ($LASTEXITCODE -ne 0) { throw "Falha em $($test.Name)" }
    }
    foreach ($test in Get-ChildItem .\tools -File -Filter 'test-*.py') {
        python $test.FullName
        if ($LASTEXITCODE -ne 0) { throw "Falha em $($test.Name)" }
    }
} finally {
    Pop-Location
}
```

A suíte cobre, entre outros pontos, serialização WDI/WMI, associação e RSN, descritores DMA, recuperação e remoção de dados sensíveis dos diagnósticos. A validação física confere detecção, varredura, WPA2, acesso à internet pela própria placa e desempenho.

[`measure-ncm865-speedtest.ps1`](src/tools/measure-ncm865-speedtest.ps1) usa o Speedtest CLI da Ookla para medir download, upload e latência ociosa, sob download e sob upload. Informe `-ServerId` para fixar o servidor. Com `-ReferenceInterfaceIndex`, o script mede primeiro o adaptador de referência e depois a NCM865 no mesmo servidor. Cada resultado informa o índice do adaptador. O script confere o IPv4 de origem e só publica o par depois que as duas medições passam nas verificações. Use `Get-NetAdapter` para identificar o índice do tethering USB e `-SpeedtestPath` quando o executável estiver fora do `PATH`.

### Empacotamento de teste

[`src/package.cmd`](src/package.cmd) reúne o binário, o INF, o firmware WLAN, os dados da placa, o microcódigo PHY e a base regulatória PCI. O modo `test` usa um certificado de desenvolvimento e escreve por padrão em `src/build/current-test/`.

O empacotador lê os dois arquivos ELF na pasta do pacote original. Para reproduzir um pacote já validado, execute o comando abaixo a partir da raiz com o thumbprint do certificado local e os caminhos do firmware WLAN validado e da base regulatória PCI. O quarto argumento é obrigatório. Se o terceiro argumento ficar vazio, o script usa o firmware WLAN do pacote original, que pode diferir do de um pacote já validado.

```powershell
.\src\package.cmd test $thumbprint $firmwareValidado $regdbPci
```

Um quinto argumento opcional define outra pasta de saída. Caminhos relativos de saída são interpretados a partir de `src/`.

### Instalação e publicação

A tag `v0.100.201` preserva o código da versão medida. Para publicar o código, envie essa tag ao GitHub e crie uma pre-release a partir dela. O GitHub fornece os arquivos de código automaticamente. Para anexar um pacote binário, confirme as permissões de redistribuição do firmware, dos dados de placa, do microcódigo e da base regulatória.

Para preparar uma submissão sem certificado de desenvolvimento, execute o empacotador na revisão da tag, com o WDK e os mesmos insumos do pacote validado.

```powershell
.\src\package.cmd unsigned unused $firmwareValidado $regdbPci
```

O pacote precisa de assinatura aceita pelo kernel para funcionar com o modo de teste desativado. Para validação no Windows 10 Desktop, a Microsoft oferece assinatura por atestação no Partner Center, com conta no Hardware Developer Program e certificado EV associado. Para distribuição de produção, use o fluxo de compatibilidade com HLK. [Opções de assinatura da Microsoft](https://learn.microsoft.com/windows-hardware/drivers/dashboard/driver-signing-offerings)

Depois de receber o pacote da Microsoft, confira o catálogo e o binário com a política de assinatura do kernel e execute o instalador em um terminal elevado. O instalador usa o PnPUtil e preserva o resultado da instalação. Se já houver um driver com classificação superior, confirme no Gerenciador de Dispositivos qual versão ficou selecionada.

```powershell
signtool.exe verify /kp /c .\pacote\ncm865-diag.cat .\pacote\ncm865-diag.sys
.\src\tools\install-ncm865.cmd .\pacote
```

Com o pacote oficial instalado e uma conexão de reserva disponível, desative o modo de teste com `bcdedit.exe /set TESTSIGNING OFF` em terminal elevado e reinicie. Confirme a versão carregada, PnP, varredura, WPA2 e HTTPS pela placa. [Política de assinatura do kernel](https://learn.microsoft.com/windows-hardware/drivers/install/kernel-mode-code-signing-policy--windows-vista-and-later-) · [Configuração TESTSIGNING](https://learn.microsoft.com/windows-hardware/drivers/install/the-testsigning-boot-configuration-option)

## Automação e continuidade

- **Regras comuns.** [`AGENTS.md`](AGENTS.md) fica na raiz e reúne as regras do projeto, como validação, registro de evidências, segurança de DMA e privacidade.
- **Codex.** Em um workspace confiável, [`.codex/config.toml`](.codex/config.toml) direciona o Codex para [`.codex/WORKFLOW.md`](.codex/WORKFLOW.md), que define a execução autônoma do plano e o procedimento de reinício. [`continuous-work.ps1`](.scripts/continuous-work.ps1) retoma esse fluxo a partir da raiz. Para uso manual, informe `-SessionId`. Para a tarefa agendada, salve o ID em `.scripts/codex-session.local`, ignorado pelo Git. [`continuous-work-task-schedule.ps1`](.scripts/continuous-work-task-schedule.ps1) registra a tarefa `CodexDriverNCM865` ou atualiza apenas sua ação. A tarefa dispara no logon e executa o script diretamente no PowerShell. A retomada depende de uma sessão válida do Codex e de internet disponível. Use `-WhatIf` para conferir a operação sem aplicá-la.
- **OpenCode.** [`opencode.json`](opencode.json) carrega [`.opencode/AGENTS.md`](.opencode/AGENTS.md) junto às regras comuns desde o início da sessão. [Documentação de instruções do OpenCode](https://opencode.ai/docs/instructions/).
- **Rotação de modelos.** [`rotate-agents.ps1`](.scripts/rotate-agents.ps1) coordena sessões OpenCode e pode chamar o Antigravity conforme a fila configurada. Usa [`PORT.md`](PORT.md) para o handoff e mantém o estado local em `.scripts/agent-cooldowns.json`. As instruções do Antigravity estão em [`.gemini/GEMINI.md`](.gemini/GEMINI.md).

## Licença e dados locais

O código do port usa a licença MIT descrita em [`src/LICENSE`](src/LICENSE). Mantenha os arquivos originais do fornecedor na pasta indicada na estrutura do workspace. O Git ignora essa pasta, e ela precisa ser preenchida localmente para o empacotamento.

Antes de versionar diagnósticos ou capturas, remova identificadores de máquina, dados de rede e credenciais. Mantenha builds, pacotes assinados, logs, certificados e estado de execução local fora do Git. Qualquer alteração na inicialização do driver deve preservar a regra de liberar memória DMA apenas após a confirmação de que o dispositivo deixou de usá-la.
