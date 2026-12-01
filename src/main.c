/* main.c - interface em texto do Card Markets
 *
 * Os jogadores se revezam no mesmo computador ("hotseat"). Entre uma vez e
 * outra aparece uma tela de troca, para ninguem ver as cartas do outro.
 *
 * Este arquivo so cuida de ler e mostrar coisas: todas as regras ficam no
 * TAD Partida. Os textos estao sem acentos de proposito, para aparecerem
 * certos em qualquer terminal (inclusive o do Windows).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "partida.h"
#include "historico.h"
#include "bot.h"
#include "salvamento.h"

#define TAM_LINHA 128
#define MAX_OFERTAS_TELA 32
#define LINHAS_HISTORICO 6   /* quantas jogadas recentes aparecem na tela */

/* Mostra as ultimas jogadas, da mais antiga para a mais recente.
 * O historico em si e o TAD Historico (fila circular), em historico.h. */
static void historico_mostra(const Historico *h) {
    int i, total = historico_total(h);
    int primeira = total > LINHAS_HISTORICO ? total - LINHAS_HISTORICO : 0;
    printf("ULTIMOS ACONTECIMENTOS\n");
    if (total == 0) {
        printf("    (a partida acabou de comecar)\n");
    }
    for (i = primeira; i < total; i++) {
        printf("    %s\n", historico_linha(h, i));
    }
    printf("\n");
}

/* ---------- entrada e tela ---------- */

static void limpa_tela(void) {
    printf("\033[2J\033[H");   /* codigo ANSI: limpa a tela e volta ao topo */
}

/* Le uma linha do teclado. Se a entrada acabar (Ctrl+D / Ctrl+Z), encerra. */
static void le_linha(char *buf) {
    if (fgets(buf, TAM_LINHA, stdin) == NULL) {
        printf("\nEntrada encerrada. Ate mais!\n");
        exit(0);
    }
}

/* Le um numero inteiro. Saida: 1 se o usuario digitou um numero, 0 se nao. */
static int le_inteiro(const char *pergunta, int *valor) {
    char buf[TAM_LINHA];
    printf("%s", pergunta);
    le_linha(buf);
    return sscanf(buf, "%d", valor) == 1;
}

static void espera_enter(void) {
    char buf[TAM_LINHA];
    printf("\nPressione Enter para continuar...");
    le_linha(buf);
}

/* Jogadores aparecem na tela como 1, 2, 3, 4 (internamente sao 0 a 3). */
static int nome(int id) {
    return id + 1;
}

/* ---------- partes da tela ---------- */

static void mostra_mesa(const Partida *p, int jogador) {
    const Mesa *m = partida_mesa(p);
    int i, soma_conhecida = 0, conhecidas = 0;

    printf("MESA (soma das 8 cartas = valor final de cada contrato)\n  ");
    for (i = 0; i < MESA_TAM; i++) {
        const PosicaoMesa *pos = &m->pos[i];
        if (pos->revelada) {
            printf("[%2d] ", pos->valor);
        } else if (pos->visto_por == jogador) {
            printf("(%2d) ", pos->valor);
        } else {
            printf("[ ?] ");
        }
        if (mesa_visivel_para(m, i, jogador)) {
            soma_conhecida += pos->valor;
            conhecidas++;
        }
    }
    printf("\n  [n] = revelada a todos   (n) = so voce viu   [ ?] = escondida\n");
    printf("  Voce conhece %d cartas, que somam %d.\n\n", conhecidas, soma_conhecida);
}

static void mostra_lista_ofertas(const Partida *p, TipoOferta tipo, int jogador) {
    Oferta v[MAX_OFERTAS_TELA];
    int n = mercado_lista(partida_mercado(p), tipo, v, MAX_OFERTAS_TELA);
    int i;

    if (n == 0) {
        printf("    (nenhuma)\n");
        return;
    }
    for (i = 0; i < n; i++) {
        printf("    #%-3d preco %2d   Jogador %d%s\n", v[i].id, v[i].preco,
               nome(v[i].jogador), v[i].jogador == jogador ? "  (sua)" : "");
    }
}

static void mostra_mercado(const Partida *p, int jogador) {
    printf("MERCADO\n");
    printf("  Querem VENDER (aceitar = voce COMPRA):\n");
    mostra_lista_ofertas(p, OFERTA_VENDA, jogador);
    printf("  Querem COMPRAR (aceitar = voce VENDE):\n");
    mostra_lista_ofertas(p, OFERTA_COMPRA, jogador);
    printf("\n");
}

static void mostra_contratos(const Partida *p, int jogador) {
    const Jogador *j = partida_jogador(p, jogador);
    const ListaContratos *lc = partida_contratos(p);
    int i;

    printf("SEUS CONTRATOS\n");
    if (j->num_contratos == 0) {
        printf("    (nenhum)\n");
    }
    for (i = 0; i < j->num_contratos; i++) {
        const Contrato *c = contratos_get(lc, j->contratos[i]);
        if (c->comprador == jogador) {
            printf("    Comprou do Jogador %d por %d\n", nome(c->vendedor), c->preco);
        } else {
            printf("    Vendeu ao Jogador %d por %d\n", nome(c->comprador), c->preco);
        }
    }
    printf("\n");
}

static void mostra_situacao(const Partida *p, int jogador) {
    const Jogador *j = partida_jogador(p, jogador);
    printf("Rodada %d de %d | Acoes restantes: %d | Contratos + ofertas: %d de %d"
           " | Passes seguidos: %d de %d\n\n",
           partida_rodada(p), MESA_TAM, MAX_ACOES - j->acoes,
           j->num_contratos + j->ofertas_abertas, MAX_CONTRATOS_JOGADOR,
           partida_passes_seguidos(p), partida_num_jogadores(p));
}

static void mostra_regras(void) {
    limpa_tela();
    printf("REGRAS DO CARD MARKETS\n\n");
    printf("- Ha 8 cartas viradas na mesa, de 1 a 10. A soma delas e o valor final\n");
    printf("  de cada contrato (entre 12 e 76; a media esperada e 44).\n");
    printf("- Cada jogador viu 2 dessas cartas em segredo.\n");
    printf("- COMPRAR a um preco = apostar que a soma vai dar MAIS que o preco.\n");
    printf("  VENDER a um preco  = apostar que a soma vai dar MENOS que o preco.\n");
    printf("- Na sua vez: ofertar compra, ofertar venda, aceitar uma oferta,\n");
    printf("  cancelar uma oferta sua ou passar.\n");
    printf("- Limites: 5 acoes por rodada e 5 entre contratos e ofertas abertas.\n");
    printf("- Quando todos passam em sequencia, uma carta e revelada e as ofertas\n");
    printf("  abertas sao canceladas. Contratos fechados continuam valendo.\n");
    printf("- Depois da 8a carta: quem comprou ganha (soma - preco) e quem vendeu\n");
    printf("  ganha (preco - soma). Vence quem tiver mais pontos.\n");
    espera_enter();
}

/* Tela entre uma vez e outra: esconde as cartas do jogador anterior. */
static void tela_de_troca(int jogador) {
    char buf[TAM_LINHA];
    limpa_tela();
    printf("==============================================\n");
    printf("   Passe o computador para o JOGADOR %d\n", nome(jogador));
    printf("==============================================\n\n");
    printf("Jogador %d, pressione Enter quando estiver pronto...", nome(jogador));
    le_linha(buf);
}

static void tela_final(const Partida *p) {
    const Mesa *m = partida_mesa(p);
    const ListaContratos *lc = partida_contratos(p);
    int soma = mesa_soma(m);
    int vencedores[MAX_JOGADORES], ordem[MAX_JOGADORES];
    int i, j, n;

    limpa_tela();
    printf("FIM DE JOGO\n\nCartas da mesa: ");
    for (i = 0; i < MESA_TAM; i++) {
        printf("%d%s", m->pos[i].valor, i < MESA_TAM - 1 ? " + " : "");
    }
    printf(" = %d\n\n", soma);

    printf("CONTRATOS\n");
    if (contratos_total(lc) == 0) {
        printf("    (nenhum negocio foi fechado)\n");
    }
    for (i = 0; i < contratos_total(lc); i++) {
        const Contrato *c = contratos_get(lc, i);
        printf("    Jogador %d comprou do Jogador %d por %d: comprador %+d, vendedor %+d\n",
               nome(c->comprador), nome(c->vendedor), c->preco,
               contrato_resultado(c, c->comprador, soma),
               contrato_resultado(c, c->vendedor, soma));
    }

    printf("\nPLACAR (classificacao)\n");
    partida_classificacao(p, ordem);
    for (i = 0; i < partida_num_jogadores(p); i++) {
        j = ordem[i];
        printf("    %do lugar - Jogador %d: %+d pontos\n", partida_posicao(p, j), nome(j),
               partida_jogador(p, j)->pontos);
    }

    n = partida_vencedores(p, vencedores);
    if (n == 1) {
        printf("\nVencedor: Jogador %d!\n", nome(vencedores[0]));
    } else {
        printf("\nEmpate entre os jogadores");
        for (i = 0; i < n; i++) {
            printf(" %d", nome(vencedores[i]));
        }
        printf("!\n");
    }
}

/* ---------- uma vez de jogo ---------- */

/* Executa a opcao escolhida pelo jogador da vez.
 * Saida: o resultado da acao; descreve o que aconteceu em "evento". */
static ResultadoAcao executa_opcao(Partida *p, int opcao, char *evento, char *erro) {
    int vez = partida_vez(p);
    int preco, id;
    Oferta o;
    ResultadoAcao r;

    evento[0] = '\0';
    erro[0] = '\0';

    switch (opcao) {
        case 1:
        case 2: {
            TipoOferta tipo = (opcao == 1) ? OFERTA_COMPRA : OFERTA_VENDA;
            if (!le_inteiro("Preco (8 a 80): ", &preco)) {
                strcpy(erro, "Digite um numero.");
                return ERRO_PRECO_INVALIDO;
            }
            r = partida_ofertar(p, tipo, preco);
            if (r == ACAO_OK) {
                sprintf(evento, "Jogador %d ofertou %s a %d.", nome(vez),
                        tipo == OFERTA_COMPRA ? "COMPRA" : "VENDA", preco);
            }
            return r;
        }
        case 3:
            if (!le_inteiro("Numero da oferta a aceitar (#): ", &id)) {
                strcpy(erro, "Digite o numero que aparece depois do #.");
                return ERRO_OFERTA_INEXISTENTE;
            }
            if (!mercado_busca(partida_mercado(p), id, &o)) {
                return ERRO_OFERTA_INEXISTENTE;
            }
            r = partida_aceitar(p, id);
            if (r == ACAO_OK) {
                sprintf(evento, "Jogador %d %s Jogador %d por %d (oferta #%d).",
                        nome(vez), o.tipo == OFERTA_VENDA ? "comprou do" : "vendeu para o",
                        nome(o.jogador), o.preco, id);
            }
            return r;
        case 4:
            if (!le_inteiro("Numero da sua oferta a cancelar (#): ", &id)) {
                strcpy(erro, "Digite o numero que aparece depois do #.");
                return ERRO_OFERTA_INEXISTENTE;
            }
            r = partida_cancelar(p, id);
            if (r == ACAO_OK) {
                sprintf(evento, "Jogador %d cancelou a oferta #%d.", nome(vez), id);
            }
            return r;
        case 5:
            r = partida_passar(p);
            sprintf(evento, "Jogador %d passou.", nome(vez));
            return r;
    }
    strcpy(erro, "Opcao invalida.");
    return ERRO_OFERTA_INEXISTENTE;
}

/* Guarda no historico a ultima jogada e, se a rodada acabou, a carta revelada.
 * O texto vem do TAD Replay, igual ao da versao com janela. */
static void registra(Historico *h, const Partida *p, const Sessao *s, int reveladas_antes) {
    const Replay *r = partida_replay(p);
    char linha[TAM_LINHA];
    Jogada j;

    if (replay_jogada(r, replay_total(r) - 1, &j)) {
        replay_descreve(&j, s->lugar[j.jogador] != LUGAR_HUMANO, linha, sizeof(linha));
        historico_adiciona(h, linha);
    }
    if (mesa_num_reveladas(partida_mesa(p)) > reveladas_antes) {
        salvamento_texto_fim_rodada(p, reveladas_antes + 1, linha, sizeof(linha));
        historico_adiciona(h, linha);
    }
}

/* Pergunta de sim ou nao. Saida: 1 se a resposta comecar com s ou S. */
static int pergunta_sim(const char *pergunta) {
    char buf[TAM_LINHA];
    printf("%s", pergunta);
    le_linha(buf);
    return buf[0] == 's' || buf[0] == 'S';
}

/* Monta uma sessao nova perguntando quantos jogadores, quantos humanos e o
 * nivel do computador. Os humanos ocupam os primeiros lugares. */
static void configura_sessao(Sessao *s) {
    int num, humanos, n_nivel = 2, j, lugar[MAX_JOGADORES];

    while (!le_inteiro("Quantos jogadores (3 ou 4)? ", &num) ||
           num < MIN_JOGADORES || num > MAX_JOGADORES) {
        printf("Digite 3 ou 4.\n");
    }
    printf("\nOs outros lugares sao ocupados por jogadores do computador.\n");
    while (!le_inteiro("Quantos jogadores HUMANOS? ", &humanos) ||
           humanos < 0 || humanos > num) {
        printf("Digite um numero de 0 a %d.\n", num);
    }
    if (humanos < num) {
        while (!le_inteiro("Nivel do computador (1 facil, 2 medio, 3 dificil)? ", &n_nivel) ||
               n_nivel < 1 || n_nivel > 3) {
            printf("Digite 1, 2 ou 3.\n");
        }
    }
    for (j = 0; j < MAX_JOGADORES; j++) {
        lugar[j] = (j < humanos) ? LUGAR_HUMANO : n_nivel - 1;
    }
    sessao_inicia(s, num, lugar);
}

static int conta_humanos(const Sessao *s) {
    int j, n = 0;
    for (j = 0; j < s->num_jogadores; j++) {
        if (s->lugar[j] == LUGAR_HUMANO) n++;
    }
    return n;
}

/* Joga a partida ate o fim. Salva depois de cada jogada.
 * Saida: 1 se a partida terminou, 0 se o jogador escolheu sair. */
static int joga_partida(Partida *p, const Sessao *s, Historico *h) {
    int opcao, vez, ultimo_humano = -1, reveladas;
    int humanos = conta_humanos(s);
    char mensagem[TAM_LINHA] = "";  /* erro para o jogador da vez */
    char evento[TAM_LINHA], erro[TAM_LINHA];
    ResultadoAcao r;

    while (!partida_encerrada(p)) {
        vez = partida_vez(p);
        reveladas = mesa_num_reveladas(partida_mesa(p));

        /* vez do computador: joga sozinho */
        if (s->lugar[vez] != LUGAR_HUMANO) {
            bot_joga(p, (NivelBot) s->lugar[vez], evento, TAM_LINHA);
            registra(h, p, s, reveladas);
            salvamento_grava(ARQUIVO_SALVO, s, p);
            continue;
        }

        /* Tela de troca so quando outro humano vai jogar (com um humano so,
         * nao ha de quem esconder as cartas). */
        if (humanos > 1 && vez != ultimo_humano) {
            tela_de_troca(vez);
        }
        ultimo_humano = vez;

        limpa_tela();
        printf("=== VEZ DO JOGADOR %d ===\n\n", nome(vez));
        mostra_situacao(p, vez);
        mostra_mesa(p, vez);
        mostra_mercado(p, vez);
        mostra_contratos(p, vez);
        historico_mostra(h);
        if (mensagem[0] != '\0') {
            printf(">> %s\n\n", mensagem);
            mensagem[0] = '\0';
        }

        printf("1) Ofertar COMPRA   2) Ofertar VENDA   3) Aceitar oferta\n");
        printf("4) Cancelar oferta  5) Passar a vez    6) Ver regras   0) Sair\n");
        if (!le_inteiro("Escolha: ", &opcao)) {
            strcpy(mensagem, "Digite o numero de uma opcao.");
            continue;
        }
        if (opcao == 0) {
            printf("\nA partida esta salva. Abra o jogo de novo para continuar.\n");
            return 0;
        }
        if (opcao == 6) {
            mostra_regras();
            continue;
        }

        r = executa_opcao(p, opcao, evento, erro);
        if (r != ACAO_OK) {
            strcpy(mensagem, erro[0] != '\0' ? erro : partida_mensagem(r));
            continue;   /* acao recusada: o mesmo jogador tenta de novo */
        }
        registra(h, p, s, reveladas);
        salvamento_grava(ARQUIVO_SALVO, s, p);   /* salva a cada jogada */
    }
    return 1;
}

/* Replay em texto: todas as jogadas da partida, rodada por rodada. */
static void mostra_replay(const Partida *p, const Sessao *s) {
    const Replay *r = partida_replay(p);
    int i, n = replay_total(r);
    char linha[TAM_LINHA];
    Jogada j, prox;

    limpa_tela();
    printf("REPLAY: todas as %d jogadas da partida\n\n", n);
    for (i = 0; i < n; i++) {
        replay_jogada(r, i, &j);
        replay_descreve(&j, s->lugar[j.jogador] != LUGAR_HUMANO, linha, sizeof(linha));
        printf("  R%d  %s\n", j.rodada, linha);
        if (!replay_jogada(r, i + 1, &prox) || prox.rodada > j.rodada) {
            salvamento_texto_fim_rodada(p, j.rodada, linha, sizeof(linha));
            printf("      -- %s\n", linha);
        }
    }
    espera_enter();
}

/* Placar acumulado da sessao (a partir da 2a partida). */
static void mostra_sessao(const Sessao *s) {
    int ordem[MAX_JOGADORES], i, j;
    if (s->partidas < 2) return;
    printf("\nPLACAR DA SESSAO (%d partidas)\n", s->partidas);
    sessao_classificacao(s, ordem);   /* Insertion Sort */
    for (i = 0; i < s->num_jogadores; i++) {
        j = ordem[i];
        printf("    %do - Jogador %d: %+d pontos, %d vitoria(s)\n", i + 1, nome(j),
               s->pontos[j], s->vitorias[j]);
    }
}

/* ---------- programa principal ---------- */

int main(void) {
    Partida *p = NULL;
    Sessao sessao;
    Historico historico;
    unsigned int contador = 0;
    int opcao;

    historico_inicia(&historico);
    limpa_tela();
    printf("=========================\n");
    printf("      CARD MARKETS\n");
    printf("=========================\n\n");
    printf("Negocie contratos que valem a soma de 8 cartas escondidas.\n\n");

    /* continuar a partida salva, se houver */
    if (salvamento_existe(ARQUIVO_SALVO)) {
        p = salvamento_carrega(ARQUIVO_SALVO, &sessao);
        if (p != NULL && pergunta_sim("Existe uma partida salva. Continuar? (s/n) ")) {
            salvamento_refaz_historico(p, &sessao, &historico);
        } else {
            partida_libera(p);
            p = NULL;
        }
    }
    if (p == NULL) {
        configura_sessao(&sessao);
        p = partida_cria(sessao.num_jogadores, (unsigned int) time(NULL));
        if (p == NULL) {
            printf("Erro ao criar a partida.\n");
            return 1;
        }
        salvamento_grava(ARQUIVO_SALVO, &sessao, p);
    }

    for (;;) {
        if (!partida_encerrada(p)) {
            if (!joga_partida(p, &sessao, &historico)) {
                partida_libera(p);
                return 0;   /* saiu no meio: fica salva */
            }
            sessao_registra(&sessao, p);                 /* placar acumulado */
            salvamento_grava(ARQUIVO_SALVO, &sessao, p);
        }

        do {
            tela_final(p);
            mostra_sessao(&sessao);
            printf("\n1) Proxima partida (mesma mesa)   2) Ver todas as jogadas   0) Sair\n");
            while (!le_inteiro("Escolha: ", &opcao) || opcao < 0 || opcao > 2) {
                printf("Digite 0, 1 ou 2.\n");
            }
            if (opcao == 2) mostra_replay(p, &sessao);
        } while (opcao == 2);

        if (opcao == 0) break;

        /* proxima partida: nova semente, mesma sessao */
        partida_libera(p);
        p = partida_cria(sessao.num_jogadores, (unsigned int) time(NULL) * 2654435761u + ++contador);
        if (p == NULL) {
            printf("Erro ao criar a partida.\n");
            return 1;
        }
        historico_inicia(&historico);
        salvamento_grava(ARQUIVO_SALVO, &sessao, p);
    }

    partida_libera(p);
    return 0;
}
