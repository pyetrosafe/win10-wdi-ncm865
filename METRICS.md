# Métricas de teste — tethering e NCM865

Registro compacto conforme os itens 4 e 7 do `PLAN.md`. Medições padrão: Speedtest Web **Multi** no servidor **Life Tecnologia (Marília)**, interfaces alternadas em contextos separados, rota e conexões TCP comprovadas; NCM865 em 5 GHz, 802.11ac, canal 149, salvo indicado. Decimais com vírgula; campos separados por `|`.

## Log de tethering

Referência atual = mediana dos **3 últimos registros válidos** abaixo. Reaproveitar por até **6 horas** contadas do último teste registrado; só refazer o teste do tethering quando o prazo expirar (ou quando servidor, ponto de acesso ou canal tornarem a referência não comparável), acrescentando uma nova linha ao final.

`data_hora | download_mbps | upload_mbps | idle_ms | download_ms | upload_ms | servidor | banda/PHY/canal`

2026-12-18 01:13:39 | 335,10 | 320,88 | 4 | 108 | 171 | Life Tecnologia (Marília) | 5 GHz/802.11ac/149
2026-12-18 01:21:54 | 337,90 | 319,53 | 4 | 97 | 173 | Life Tecnologia (Marília) | 5 GHz/802.11ac/149
2026-12-18 01:28:42 | 339,42 | 321,65 | 11 | 105 | 157 | Life Tecnologia (Marília) | 5 GHz/802.11ac/149

2026-12-18 01:34:26 | 333,44 | 317,92 | 5 | 104 | 164 | Life Tecnologia (Marília) | 5 GHz/802.11ac/149

**Referência atual (mediana dos 3 últimos):** download **337,90 Mbps**, upload **319,53 Mbps**, latências ociosa/download/upload **5/104/164 ms**. Validade: até 2026-12-18 07:34:26. As três linhas iniciais foram semeadas das medições pareadas das versões v0.100.198, v0.100.199 e v0.100.200; o horário é o do commit que registrou cada medição. Medições pareadas anteriores permanecem em `PORT.md`.

## Versões -> métricas da NCM865

`versão | data | download_mbps | upload_mbps | idle_ms | download_ms | upload_ms | rodadas | servidor | observação`

v0.100.133 | 2026-12-16 | 0,93 | 0,27 | 1409 | 2191 | 4111 | 1 | Life Tecnologia (Marília) | linha de base; triagem
v0.100.160 | 2026-12-17 | 57,05 | 44,18 | 3 | 5 | 412 | 1 | Life Tecnologia (Marília) | referência inicial do PLAN.md; triagem
v0.100.162 | 2026-12-17 | 80,65 | 63,71 | 3 | 5 | 378 | 1 | Life Tecnologia (Marília) | triagem
v0.100.163 | 2026-12-17 | 65,43 | 121,72 | 3 | 6 | 322 | 1 | Life Tecnologia (Marília) | triagem
v0.100.164 | 2026-12-17 | 31,65 | 176,20 | 3 | 7 | 268 | 2 | Life Tecnologia (Marília) | 2ª rodada: 92,31/174,96 e 3/6/252 ms
v0.100.165 | 2026-12-17 | 49,69 | 172,34 | 3 | 6 | 72 | 1 | Life Tecnologia (Marília) | triagem
v0.100.166 | 2026-12-17 | 43,12 | 174,13 | 3 | 8 | 267 | 1 | Life Tecnologia (Marília) | triagem
v0.100.167 | 2026-12-17 | 54,93 | 173,94 | 3 | 8 | 229 | 1 | Life Tecnologia (Marília) | triagem
v0.100.168 | 2026-12-17 | 116,63 | 173,95 | 3 | 7 | 238 | 1 | Life Tecnologia (Marília) | triagem
v0.100.169 | 2026-12-17 | 177,69 | 164,13 | 3 | 11 | 259 | 2 | Life Tecnologia (Marília) | 2ª: 188,83/159,30 e 3/13/254; reteste: 79,69/175,98 e 3/7/320; QoS: 131,63/150,58 e 3/10/223
v0.100.170 | 2026-12-17 | 116,42 | 179,50 | 3 | 8 | 253 | 1 | Life Tecnologia (Marília) | triagem
v0.100.171 | 2026-12-17 | 79,74 | 135,56 | 3 | 6 | 305 | 1 | Life Tecnologia (Marília) | triagem
v0.100.172 | 2026-12-17 | 57,17 | 171,32 | 3 | 9 | 230 | 1 | Life Tecnologia (Marília) | triagem
v0.100.173 | 2026-12-17 | 74,60 | 159,62 | 3 | 6 | 265 | 1 | Life Tecnologia (Marília) | triagem
v0.100.174 | 2026-12-17 | 24,03 | 145,03 | 14 | 20 | 19 | 2 | Life Tecnologia (Marília) | 2ª rodada: 19,41/150,87 e 14/18/18 ms
v0.100.175 | 2026-12-17 | 22,11 | 152,26 | 11 | 19 | 20 | 1 | Life Tecnologia (Marília) | triagem
v0.100.176 | 2026-12-17 | 29,41 | 136,74 | 14 | 26 | 17 | 1 | Life Tecnologia (Marília) | triagem
v0.100.177 | 2026-12-17 | 49,65 | 120,02 | 14 | 40 | 18 | 1 | Life Tecnologia (Marília) | triagem
v0.100.178 | 2026-12-17 | 34,29 | 123,30 | 14 | 24 | 15 | 1 | Life Tecnologia (Marília) | triagem; exploratória fora do protocolo: 33,74/127,86 e 23/23/18 ms
v0.100.179 | 2026-12-17 | 15,60 | 172,85 | 20 | 20 | 252 | 1 | Internet Way (Marília) | triagem; Life Tecnologia falhou na latência
v0.100.180 | 2026-12-17 | 50,97 | 165,51 | 3 | 11 | 241 | 2 | Life Tecnologia (Marília) | 1ª rodada sem tethering: 21,21/165,81 e 3/11/301 ms; rodada pareada
v0.100.182 | 2026-12-17 | 43,46 | 171,19 | 3 | 10 | 186 | 1 | Life Tecnologia (Marília) | triagem pareada
v0.100.183 | 2026-12-17 | 48,71 | 172,84 | 3 | 8 | 198 | 1 | Life Tecnologia (Marília) | triagem pareada
v0.100.184 | 2026-12-17 | 94,01 | 173,97 | 3 | 8 | 263 | 1 | Life Tecnologia (Marília) | triagem pareada; controle v0.100.169 na mesma sessão: 79,69/175,98 e 3/7/320 ms
v0.100.185 | 2026-12-17 | 48,60 | 195,79 | 3 | 9 | 204 | 1 | Life Tecnologia (Marília) | triagem pareada
v0.100.186 | 2026-12-17 | 34,08 | 211,26 | 3 | 11 | 241 | 1 | Life Tecnologia (Marília) | triagem pareada
v0.100.187 | 2026-12-17 | 48,83 | 215,75 | 3 | 10 | 243 | 1 | Life Tecnologia (Marília) | triagem pareada
v0.100.188 | 2026-12-17 | 33,18 | 213,27 | 3 | 12 | 214 | 1 | Life Tecnologia (Marília) | triagem pareada
v0.100.189 | 2026-12-18 | 66,73 | 216,99 | 3 | 10 | 244 | 1 | Life Tecnologia (Marília) | triagem pareada
v0.100.190 | 2026-12-18 | 48,53 | 206,26 | 3 | 11 | 226 | 1 | Life Tecnologia (Marília) | triagem pareada
v0.100.191 | 2026-12-18 | 56,13 | 214,87 | 3 | 8 | 229 | 1 | Life Tecnologia (Marília) | triagem pareada
v0.100.192 | 2026-12-18 | 66,95 | 209,62 | 3 | 10 | 275 | 1 | Life Tecnologia (Marília) | triagem pareada
v0.100.193 | 2026-12-18 | 237,11 | 207,98 | 3 | 13 | 157 | 3 | Life Tecnologia (Marília) | mediana de 3 rodadas pareadas
v0.100.194 | 2026-12-18 | 106,84 | 212,37 | 3 | 8 | 251 | 2 | Life Tecnologia (Marília) | 2ª rodada: 152,30/213,58 e 3/9/187 ms
v0.100.195 | 2026-12-18 | 287,94 | 230,12 | 3 | 19 | 211 | 1 | Life Tecnologia (Marília) | triagem pareada
v0.100.196 | 2026-12-18 | 54,58 | 232,78 | 3 | 12 | 182 | 1 | Life Tecnologia (Marília) | triagem pareada
v0.100.197 | 2026-12-18 | 214,72 | 223,28 | 3 | 7 | 228 | 1 | Life Tecnologia (Marília) | triagem pareada
v0.100.198 | 2026-12-18 | 173,33 | 230,34 | 3 | 5 | 178 | 1 | Life Tecnologia (Marília) | triagem pareada
v0.100.199 | 2026-12-18 | 208,48 | 228,09 | 3 | 6 | 223 | 1 | Life Tecnologia (Marília) | triagem pareada
v0.100.200 | 2026-12-18 | 205,73 | 247,81 | 3 | 6 | 179 | 1 | Life Tecnologia (Marília) | triagem pareada

Sem linha: v0.100.181 (falhou na validação WPA2/HTTPS). Quando há mais de uma rodada sem mediana publicada, a linha usa a primeira rodada do protocolo e registra as demais em `observação`. A `data` é a data do commit que registrou a medição em `PORT.md`. Sondas HTTPS e versões anteriores à v0.100.160 não são incluídas por usarem metodologia não comparável ao Speedtest Web; consulte `PORT.md` se necessário.

v0.100.201 | 2026-12-18 | 171,77 | 304,38 | 3 | 6 | 216,5 | 2 | Life Tecnologia (Marília) | mediana de triagem de duas rodadas

## Melhores resultados por métrica (entre as linhas acima)

- **Download:** 287,94 Mbps — v0.100.195 (triagem de 1 rodada). Melhor mediana de 3 rodadas: 237,11 Mbps — v0.100.193.
- **Upload:** 304,38 Mbps — v0.100.201 (mediana de 2 rodadas). Melhor mediana de 3 rodadas: 207,98 Mbps — v0.100.193.
- **Latência ociosa:** 3 ms — várias versões (ex.: v0.100.198, v0.100.199, v0.100.200).
- **Latência sob download:** 5 ms — v0.100.162 e v0.100.198 (triagem de 1 rodada).
- **Latência sob upload:** 15 ms — v0.100.178 (triagem de 1 rodada; throughput menor). Melhor valor das versões recentes: 157 ms — v0.100.193 (mediana de 3 rodadas).

Atenção: quase todos os extremos acima vêm de triagem de 1 rodada; use-os para orientar a investigação, não como prova de regressão. Compare sempre no mesmo servidor e modo e prefira medianas de 3 rodadas para concluir.
