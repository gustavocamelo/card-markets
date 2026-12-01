# Card Markets

Projeto da disciplina **Estruturas de Dados (1001098)** — UFSCar, 2026/2.

Jogo de negociação inspirado no Figgie: os jogadores compram e vendem contratos cujo valor final é a soma de 8 cartas viradas para baixo (valores de 1 a 10). As cartas são reveladas uma por rodada e, no fim, vence quem tiver a maior pontuação.

![Tela do jogo](docs/imagens/tela-jogo.png)

## Como jogar

### No navegador

A versão web roda direto no navegador, sem instalar nada: **[abrir o Card Markets no navegador](https://claude.ai/artifact/5kxX2mcmKC1yTQtb6bD5oE)**. O link começa privado e só abre para quem o dono compartilhar. Nessa versão, a partida salva dura só enquanto a aba estiver aberta.

### Versão com janela (Windows) — recomendada

1. Baixe o arquivo **[`windows/CardMarkets.exe`](https://github.com/gustavocamelo/card-markets/raw/main/windows/CardMarkets.exe)** (ou abra a pasta `windows` e clique no botão de download).
2. Dê dois cliques no arquivo. Não precisa instalar nada.
3. Se aparecer o aviso azul *"O Windows protegeu o computador"*, clique em **Mais informações → Executar assim mesmo**. O aviso aparece porque o programa não tem assinatura digital paga, o que é normal em projetos de estudante.

**Controles:** tudo funciona com o mouse. Clique numa oferta do mercado para selecioná-la e depois em *Aceitar*. Atalhos: `C` oferta compra, `V` oferta venda, `P` passa a vez, `Enter` na tela de troca de jogador, `F11` tela cheia. Clique no preço para digitar, ou use a roda do mouse.

### Versão de terminal (qualquer sistema)

Precisa de um compilador C (`gcc`) e do `make`. Dentro da pasta do projeto, `make run` compila e abre o jogo.

- **Sem instalar nada:** na página do repositório, clique em **Code → Codespaces → Create codespace on main**, abra o terminal e digite `make run`.
- **Linux:** `sudo apt install build-essential`
- **Mac:** `xcode-select --install`
- **Windows:** [MSYS2](https://www.msys2.org/) com `pacman -S gcc make`, ou o [WSL](https://learn.microsoft.com/pt-br/windows/wsl/install)

### Compilar a versão com janela

A interface gráfica usa a biblioteca [raylib](https://www.raylib.com/) **5.5**.

- **Windows (MSYS2, terminal UCRT64):** `pacman -S mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-raylib make` e depois `make gui`
- **Mac:** `brew install raylib` e depois `make gui`
- **Linux:** compile a raylib 5.5 [a partir do código-fonte](https://github.com/raysan5/raylib/wiki/Working-on-GNU-Linux) e rode `make gui RAYLIB_DIR=/caminho/para/raylib/src`
- **Gerar o `.exe` a partir do Linux:** com o MinGW e a raylib compilada para Windows, `make windows RAYLIB_WIN_DIR=/pasta/com/raylib.h/e/libraylib.a` (depois copie `build/CardMarkets.exe` para a pasta `windows/`)

### Todos os comandos

```
make          # versão de terminal
make run      # compila e abre a versão de terminal
make gui      # versão com janela (precisa da raylib)
make test     # roda todos os testes
make campeonato  # compara os níveis do computador em milhares de partidas
make web      # versão de navegador em build/web (precisa do emscripten)
make clean    # apaga os arquivos gerados
```

### Partida

- 3 ou 4 jogadores. Cada lugar pode ser ocupado por um **humano** ou pelo **computador**: dá para jogar sozinho contra o computador, com amigos, ou só assistir o computador jogar.
- Os humanos se revezam no **mesmo computador**. Entre a vez de um humano e a de outro aparece uma tela pedindo para passar o computador, para ninguém ver as cartas do outro.
- O computador joga com a mesma informação de um humano: só vê as cartas reveladas, as 2 que ele viu em segredo e as ofertas do mercado.
- O computador tem três níveis:
  - **fácil:** estima a soma com erros e às vezes se distrai;
  - **médio:** decide pelas cartas que conhece;
  - **difícil:** também tira pistas das ofertas dos outros jogadores.
- **Nomes:** na tela inicial, clique no nome de cada lugar para digitar o nome do jogador.
- **Primeira partida:** um tour rápido mostra cada parte da tela. Ele pode ser aberto de novo em *Regras → Tour pela tela*.
- **Sons e animações:** cartas distribuídas uma a uma, ofertas entrando no mercado, sons de negócio e de fim de rodada. O botão *Som* (ou a tecla `M`) liga e desliga o som.
- **Destaques no fim:** melhor negócio, pior negócio, quem mais negociou e quem mais ofertou.
- **Salvar e continuar:** o jogo salva sozinho depois de cada jogada, no arquivo `cardmarkets_salvo.txt`. Se fechar no meio, ao abrir de novo aparece **Continuar partida salva**.
- **Placar acumulado:** no fim da partida, **Próxima partida** joga de novo com a mesma mesa e soma os pontos e as vitórias de cada lugar.
- **Replay:** no fim da partida, **Ver replay** mostra a partida inteira, jogada por jogada, com todas as cartas à mostra. A versão de terminal lista todas as jogadas.
- Em 6.000 partidas simuladas com um bot de cada nível, os resultados por partida foram: difícil +6,2 pontos e 43% de vitórias; médio +3,8 e 33%; fácil −10,0 e 20%. Para repetir: `make campeonato`.
- Na sua vez, você vê as cartas reveladas e as 2 que só você viu, o mercado de ofertas, seus contratos e as últimas jogadas.
- A versão com janela também mostra a **soma esperada** das cartas, calculada com base nas cartas que você conhece, para ajudar a decidir o preço.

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
├── src/          # implementações (.c), main.c (terminal) e gui.c (janela)
├── tests/        # um programa de teste por módulo (make test)
├── assets/       # fontes (licença OFL) e ícone da versão com janela
├── windows/      # CardMarkets.exe pronto para jogar
├── web/          # página da versão de navegador (make web)
└── docs/
    ├── fase1/    # entrega da Fase 1 (proposta e modelagem)
    └── imagens/  # capturas de tela
```

## Módulos

| Módulo | Estrutura de dados | Responsabilidade |
|---|---|---|
| baralho | pilha em vetor[40] | criar, embaralhar (Fisher-Yates) e sortear do topo |
| mesa | vetor de PosicaoMesa[8] | cartas escondidas, quem viu cada uma, revelar, somar e estimar a soma |
| contrato | vetor de Contrato[10], ID = índice | negócios fechados e cálculo do resultado |
| jogador | struct por jogador | pontuação, IDs dos contratos e limites de ações e contratos |
| mercado | duas listas encadeadas ordenadas (tipo opaco) | ofertas de compra e de venda abertas |
| partida | vetor de jogadores com índice circular (tipo opaco) | turnos, rodadas, fim de jogo, liquidação, classificação e reconstrução |
| historico | fila circular em vetor[8] | últimas jogadas, mostradas nas duas interfaces |
| replay | fila encadeada (início e fim) | todas as jogadas da partida, para replay e salvamento |
| ordenacao | Insertion Sort estável | classificação por pontos (partida e sessão) |
| sessao | vetores paralelos por jogador | lugares, pontos e vitórias acumulados |
| salvamento | arquivo texto | grava semente + jogadas; para continuar, recria a partida reaplicando as jogadas |
| estatisticas | percurso dos contratos e da fila de jogadas | destaques do fim da partida |
| bot | tabela de parâmetros por nível | jogadores controlados pelo computador (fácil, médio e difícil) |
| main.c | — | interface em texto |
| gui.c | — | interface com janela (raylib): mesma Partida, outra forma de mostrar |

## Status

- [x] Fase 1 — proposta e modelagem
- [x] Fase 2 — partida completa jogável no terminal, com testes
- [x] Versão com janela gráfica (raylib) e executável para Windows
- [x] Jogadores controlados pelo computador (3 níveis), TAD Histórico e placar ordenado
- [x] Replay, salvar e continuar, placar acumulado
- [x] Nomes, sons, animações, destaques, tour guiado e versão para navegador
- [ ] Fase 3 — refinamentos e entrega final
