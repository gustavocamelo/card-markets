# Card Markets

Projeto da disciplina **Estruturas de Dados (1001098)** — UFSCar, 2026/2.

Jogo de negociação inspirado no Figgie: os jogadores compram e vendem contratos cujo valor final é a soma de 8 cartas viradas para baixo (valores de 1 a 10). As cartas são reveladas uma por rodada e, no fim, vence quem tiver a maior pontuação.

## Como jogar

### Opção 1: no navegador, sem instalar nada (GitHub Codespaces)

1. Na página do repositório, clique em **Code → Codespaces → Create codespace on main**.
2. Espere abrir o editor no navegador e clique no **terminal**, na parte de baixo.
3. Digite `make run` e aperte Enter.

### Opção 2: no seu computador

Precisa de um compilador C (`gcc`) e do `make`.

- **Linux:** `sudo apt install build-essential`
- **Mac:** `xcode-select --install`
- **Windows:** instale o [WSL](https://learn.microsoft.com/pt-br/windows/wsl/install) e use o terminal do Ubuntu, ou o [MSYS2](https://www.msys2.org/) com `pacman -S gcc make`

Depois, dentro da pasta do projeto:

```
make        # compila
make run    # compila e abre o jogo
make test   # roda todos os testes
make clean  # apaga os arquivos gerados
```

### Partida

- 3 ou 4 jogadores se revezam no **mesmo computador**. Entre uma vez e outra aparece uma tela pedindo para passar o computador, para ninguém ver as cartas do outro.
- Na sua vez, você vê: as cartas reveladas e as 2 que só você viu, o mercado de ofertas, seus contratos e as últimas jogadas.
- Opções: ofertar compra, ofertar venda, aceitar uma oferta (pelo número `#`), cancelar uma oferta sua, passar ou ver as regras.

## Regras

1. **Jogadores:** de 3 a 4.
2. **Início:** do baralho de 40 cartas (4 de cada valor de 1 a 10) saem 8 cartas viradas. Cada jogador vê 2 delas em segredo, sem repetir.
3. **Na sua vez**, faça uma ação (ofertar compra, ofertar venda, aceitar, cancelar) ou passe.
   - **Comprar** a um preço = apostar que a soma das cartas vai dar mais que o preço.
   - **Vender** a um preço = apostar que vai dar menos.
4. **Limites:** 5 ações por rodada (depois disso você passa automaticamente) e 5 entre contratos e ofertas abertas. Preços de 8 a 80. Não é possível aceitar a própria oferta.
5. **Fim da rodada:** quando todos passam em sequência, a próxima carta é revelada e as ofertas abertas são canceladas. Contratos fechados continuam valendo.
6. **Fim do jogo:** depois da 8ª carta, quem comprou ganha `soma − preço` e quem vendeu ganha `preço − soma`. Vence quem tiver mais pontos.

## Organização do repositório

```
card-markets/
├── Makefile
├── include/      # interfaces dos TADs (.h)
├── src/          # implementações (.c) e main.c (interface em texto)
├── tests/        # um programa de teste por módulo (make test)
└── docs/
    ├── fase1/    # entrega da Fase 1 (proposta e modelagem)
    ├── fase2/    # checklist, quadro de tarefas e decisões da Fase 2
    └── reunioes/ # registro das reuniões semanais
```

## Módulos

| Módulo | Estrutura de dados | Responsabilidade |
|---|---|---|
| baralho | pilha em vetor[40] | criar, embaralhar (Fisher-Yates) e sortear do topo |
| mesa | vetor de PosicaoMesa[8] | cartas escondidas, quem viu cada uma, revelar e somar |
| contrato | vetor de Contrato[10], ID = índice | negócios fechados e cálculo do resultado |
| jogador | struct por jogador | pontuação, IDs dos contratos e limites de ações e contratos |
| mercado | duas listas encadeadas ordenadas (tipo opaco) | ofertas de compra e de venda abertas |
| partida | vetor de jogadores com índice circular (tipo opaco) | turnos, rodadas, fim de jogo e liquidação |
| main.c | — | interface em texto e histórico das jogadas (vetor circular) |

## Status

- [x] Fase 1 — proposta e modelagem
- [x] Fase 2 — partida completa jogável no terminal, com testes
- [ ] Fase 3 — refinamentos e entrega final
