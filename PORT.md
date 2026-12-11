# NCM865 no Windows 10: estado do port

Alvo: `PCI\VEN_17CB&DEV_1107&SUBSYS_E0F7105B`, Windows 10 x64 build 19045.
Pacote: `qcwlan64.sys` 3.1.0.1430, SHA-256
`e30bed58aa739f30c4bafb3ee091f6a768c9496ba9701b83a5cc18245898e439`.
Primeiro critério de aceitação: o adaptador deve indicar redes vistas pelo rádio
real em resposta a uma varredura WDI. Não há ainda resultado de varredura.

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
