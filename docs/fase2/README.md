# Fase 2 — Checkpoint técnico e implementação intermediária

Vale **20% da nota do trabalho prático**. Precisa de uma versão intermediária
**que rode e possa ser demonstrada**, com as estruturas já integradas à mecânica do jogo.

## Checklist da entrega

- [ ] estrutura principal definida e tecnicamente justificada (seção 3.1)
- [ ] interfaces dos TADs documentadas, com entrada, saída e efeito (seção 3.2)
- [ ] diagrama atualizado (seção 3.3)
- [ ] operações principais implementadas (seção 4)
- [ ] organização modular identificável no código
- [ ] integração inicial entre estrutura e mecânica do jogo (seção 4.1)
- [ ] testes das operações principais, com prints ou vídeo (seção 5)
- [ ] versão intermediária demonstrável
- [ ] problemas e melhorias registrados (seção 6)
- [ ] alterações em relação à Fase 1 registradas (seção 2.1)
- [ ] contribuições de cada integrante (seção 1)
- [ ] declaração de IA preenchida (seção 7)

## Quadro de tarefas

Preencha a coluna **Responsável** quando o grupo dividir o trabalho.
Estado: `não iniciada` / `parcial` / `concluída`.

### Código

| Tarefa | Arquivos | Responsável | Estado |
|---|---|---|---|
| Baralho: criar, embaralhar, sortear | `include/baralho.h`, `src/baralho.c` | | não iniciada |
| Mesa: montar, registrar quem viu, revelar, somar | `include/mesa.h`, `src/mesa.c` | | não iniciada |
| Contrato: criar e calcular resultado | `include/contrato.h`, `src/contrato.c` | | não iniciada |
| Jogador: estado, limites de ações e contratos | `include/jogador.h`, `src/jogador.c` | | não iniciada |
| Mercado: adicionar, buscar, remover, aceitar, listar, limpar | `include/mercado.h`, `src/mercado.c` | | não iniciada |
| Partida: turnos, rodadas, fim de jogo, liquidação | `include/partida.h`, `src/partida.c` | | não iniciada |
| Interface em texto e `main.c` | `src/main.c` | | não iniciada |
| Makefile para compilar | `Makefile` | | não iniciada |

### Testes

| Tarefa | Arquivos | Responsável | Estado |
|---|---|---|---|
| Testes do baralho e da mesa | `tests/` | | não iniciada |
| Testes do contrato e do jogador | `tests/` | | não iniciada |
| Testes do mercado | `tests/` | | não iniciada |
| Teste do fluxo oferta → aceite → contrato | `tests/` | | não iniciada |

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

## Decisões em aberto

Decidir em reunião e registrar em `docs/reunioes/`:

- [ ] Mercado com **uma lista** ou **duas** (compras e vendas separadas)?
- [ ] Ofertas cruzadas (compra ≥ venda) fecham sozinhas ou ficam no mercado?
- [ ] "Passar" conta como ação no limite de 5?
- [ ] Faixa de preço válida (sugestão: 8 a 80)
- [ ] Proibir aceitar a própria oferta
- [ ] Checar o limite de 5 contratos de **quem aceita** a oferta
