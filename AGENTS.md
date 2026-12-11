# AGENTS.md — Diretrizes de Continuidade para OpenCode (`win10-wdi-ncm865`)

## 1. Leitura Obrigatória de Início de Sessão
- **SEMPRE** leia primeiro apenas as **100 primeiras linhas** de `PORT.md` (seção `## Estado Executivo Atual (Handoff)`) antes de qualquer análise, edição ou comando.
- Não leia o restante de `PORT.md` nem arquivos grandes por inteiro, a menos que uma tarefa exija referência histórica específica.

## 2. Papel do OpenCode neste Repositório
- Foco em **ciclos curtos e determinísticos** de execução:
  1. Edição pontual de código C/WDK (`.c`, `.h`, `.inf`).
  2. Compilação com `build.cmd`.
  3. Empacotamento/assinatura de teste com `package.cmd`.
  4. Instalação/teste físico no hardware e coleta objetiva de logs/resultados.
- Evite refatorações amplas ou análises arquiteturais longas; quando necessário, registre o achado para revisão no Antigravity.

## 3. Regras Críticas de Hardware e Privacidade
- **Hardware / DMA:** Nunca libere common buffers ou memória DMA antes de garantir reset seguro/drenagem do dispositivo.
- **Privacidade no Git:** Nunca grave nem versione SSIDs reais, senhas/chaves PSK, endereços MAC, Instance IDs de dispositivo ou caminhos locais absolutos de máquina/usuário em código, logs ou documentação.

## 4. Protocolo de Encerramento (Handoff Obrigatório)
Ao concluir qualquer nova versão compilada ou teste físico no hardware, **antes de encerrar**:
1. Atualize a seção `## Estado Executivo Atual (Handoff)` no topo de `PORT.md` (mantendo-a com no máximo **80 linhas**): versão atual testada, o que foi validado e próximo passo imediato.
2. Adicione um **registro curto e objetivo** (versão, o que foi alterado/testado e resultado observado) ao final de `PORT.md`, preservando o histórico anterior.
