# Fase 2 — Checkpoint técnico e implementação intermediária

Vale **20% da nota do trabalho prático**. Precisa de uma versão intermediária
**que rode e possa ser demonstrada**, com as estruturas já integradas à mecânica do jogo.

## Checklist da entrega

- [ ] estrutura principal definida e tecnicamente justificada (seção 3.1)
- [ ] interfaces dos TADs documentadas, com entrada, saída e efeito (seção 3.2)
- [ ] diagrama atualizado (seção 3.3)
- [x] operações principais implementadas (seção 4)
- [x] organização modular identificável no código
- [x] integração inicial entre estrutura e mecânica do jogo (seção 4.1)
- [ ] testes das operações principais, com prints ou vídeo (seção 5) — testes prontos em `tests/`; falta tirar os prints
- [x] versão intermediária demonstrável
- [ ] problemas e melhorias registrados (seção 6)
- [ ] alterações em relação à Fase 1 registradas (seção 2.1)
- [ ] contribuições de cada integrante (seção 1)
- [ ] declaração de IA preenchida (seção 7)

## Quadro de tarefas

Preencha a coluna **Responsável** quando o grupo dividir o trabalho. A primeira versão do código foi
gerada com apoio de IA (Claude); cada integrante deve revisar e entender os módulos antes da entrega.
Estado: `não iniciada` / `parcial` / `concluída`.

### Código

| Tarefa | Arquivos | Responsável | Estado |
|---|---|---|---|
| Baralho: criar, embaralhar, sortear | `include/baralho.h`, `src/baralho.c` | | concluída |
| Mesa: montar, registrar quem viu, revelar, somar | `include/mesa.h`, `src/mesa.c` | | concluída |
| Contrato: criar e calcular resultado | `include/contrato.h`, `src/contrato.c` | | concluída |
| Jogador: estado, limites de ações e contratos | `include/jogador.h`, `src/jogador.c` | | concluída |
| Mercado: adicionar, buscar, remover, aceitar, listar, limpar | `include/mercado.h`, `src/mercado.c` | | concluída |
| Partida: turnos, rodadas, fim de jogo, liquidação | `include/partida.h`, `src/partida.c` | | concluída |
| Interface em texto e `main.c` | `src/main.c` | | concluída |
| Makefile para compilar | `Makefile` | | concluída |

### Testes

| Tarefa | Arquivos | Responsável | Estado |
|---|---|---|---|
| Testes do baralho e da mesa | `tests/` | | concluída |
| Testes do contrato e do jogador | `tests/` | | concluída |
| Testes do mercado | `tests/` | | concluída |
| Teste do fluxo oferta → aceite → contrato | `tests/` | | concluída |

### Documento

| Tarefa | Seção | Responsável | Estado |
|---|---|---|---|
| Estado atual e alterações da Fase 1 | 2 e 2.1 | | não iniciada |
| Estruturas e interfaces | 3.1 e 3.2 | | não iniciada |
| Diagrama atualizado | 3.3 | | não iniciada |
| Tabela de implementação e integração | 4 e 4.1 | | não iniciada |
| Tabela de testes e evidências | 5 | | não iniciada |
| Problemas e plano de conclusão | 6 | | não iniciada |
| Declaração de IA | 7 | | não iniciada |

## Decisões tomadas na implementação

Sugestões aplicadas na primeira versão do código. O grupo deve confirmar ou mudar em reunião
e registrar em `docs/reunioes/`.

- [x] Mercado com **duas listas**: compras do maior para o menor preço, vendas do menor para o maior. Preço igual mantém a ordem de chegada.
- [x] Ofertas cruzadas (compra ≥ venda) **não** fecham sozinhas: alguém precisa aceitar.
- [x] "Passar" **não** conta como ação. Ofertar, aceitar e cancelar contam.
- [x] Preço válido de **8 a 80** (menor e maior soma possíveis).
- [x] É proibido aceitar a própria oferta e cancelar a oferta de outro jogador.
- [x] O limite de 5 contratos é checado para **quem oferta e para quem aceita**.
- [x] Cartas reveladas na ordem da fileira (posição 1 a 8).
- [x] Na sua vez, o jogador faz **uma** ação ou passa, e a vez segue para o próximo.
- [x] Uma ação recusada não passa a vez: o mesmo jogador tenta de novo.

## Alterações em relação à Fase 1 (seção 2.1 do documento)

| Decisão anterior | Alteração realizada | Justificativa |
|---|---|---|
| Mercado como uma lista encadeada ordenada | Duas listas: compras e vendas | A melhor oferta de cada lado fica sempre no início da lista, como num livro de ofertas |
| Jogador guarda os IDs das ofertas abertas | Jogador guarda só a quantidade de ofertas abertas | Cada oferta já guarda o ID do dono no mercado; basta a quantidade para checar o limite de 5 |
| Partida controlada no `main.c` | TAD Partida separado (`partida.h/.c`); `main.c` só cuida da tela | Separa as regras da interface e permite testar as regras sem teclado |
| Mercado dependia de `contrato.h` | Mercado não depende de ninguém; a Partida cria o contrato ao aceitar | Módulos mais independentes e mais fáceis de testar |
| — | Histórico das últimas jogadas num vetor circular | Mostrar a cada jogador o que aconteceu desde a vez dele |

## Como gerar as evidências (seção 5)

- `make test`: roda todos os testes; o print da saída serve de evidência.
- `valgrind --leak-check=full ./build/teste_partida` (Linux/WSL): mostra que não há vazamento de memória.
- `make run`: grave um vídeo curto de uma partida com o fluxo oferta → aceite → contrato.
