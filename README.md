# Card Markets

Projeto da disciplina **Estruturas de Dados (1001098)** — UFSCar, 2026/2.

Jogo de negociação inspirado no Figgie: os jogadores compram e vendem contratos cujo valor final é a soma de 8 cartas viradas para baixo (valores de 1 a 10). As cartas são reveladas uma por rodada e, no fim, vence quem tiver a maior pontuação.

## Equipe

| RA | Nome |
|---|---|
| 856854 | Gabriel Martin Rocha |
| 858176 | Gustavo Eiji Tomita Camelo |
| 856384 | Bruno De Biase Deo |

## Organização do repositório

```
card-markets/
├── include/      # interfaces dos TADs (.h)
│   ├── baralho.h
│   ├── mesa.h
│   ├── jogador.h
│   ├── contrato.h
│   ├── mercado.h
│   └── partida.h
├── src/          # implementações (.c) e main.c
├── tests/        # testes de cada módulo
└── docs/
    ├── fase1/    # entrega da Fase 1 (proposta e modelagem)
    └── reunioes/ # registro das reuniões semanais
```

## Módulos

| Módulo | Estrutura de dados | Responsabilidade |
|---|---|---|
| baralho | pilha em vetor[40] | criar, embaralhar e sortear cartas |
| mesa | vetor de PosicaoMesa[8] | guardar as cartas escondidas, quem viu cada uma, revelar e somar |
| jogador | vetor com índice circular | pontuação, contratos, ofertas e limite de ações |
| contrato | vetor de Contrato[10] | negócios fechados e liquidação |
| mercado | lista encadeada ordenada | ofertas de compra e venda abertas |
| partida | — | turnos, rodadas e fim de jogo |

## Status

- [x] Fase 1 — proposta e modelagem
- [ ] Fase 2 — implementação
