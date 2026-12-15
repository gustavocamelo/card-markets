/* partida.c - implementação do TAD Partida */
#include <stdlib.h>
#include "partida.h"
#include "ordenacao.h"

struct partida {
    Baralho baralho;
    Mesa mesa;
    Jogador jogadores[MAX_JOGADORES];
    int num_jogadores;
    ListaContratos contratos;
    Mercado *mercado;
    int vez;              /* ID do jogador da vez */
    int passes_seguidos;  /* quantos passaram em sequência nesta rodada */
    int encerrada;
    unsigned int semente; /* recria o mesmo embaralhamento */
    Replay *replay;       /* fila com todas as jogadas feitas */
};

/* ---------- funções auxiliares ---------- */

/* Soma os pontos de cada contrato para comprador e vendedor. */
static void liquida(Partida *p) {
    int soma = mesa_soma(&p->mesa);
    int i, j;
    const Contrato *c;

    for (j = 0; j < p->num_jogadores; j++) {
        p->jogadores[j].pontos = 0;
    }
    for (i = 0; i < contratos_total(&p->contratos); i++) {
        c = contratos_get(&p->contratos, i);
        p->jogadores[c->comprador].pontos += contrato_resultado(c, c->comprador, soma);
        p->jogadores[c->vendedor].pontos += contrato_resultado(c, c->vendedor, soma);
    }
    p->encerrada = 1;
}

/* Fim da rodada: revela a próxima carta, cancela as ofertas abertas e
 * zera as ações. Se era a última carta, liquida e encerra o jogo. */
static void fim_de_rodada(Partida *p) {
    int j;

    mesa_revela_proxima(&p->mesa);
    mercado_limpa(p->mercado);
    for (j = 0; j < p->num_jogadores; j++) {
        jogador_zera_acoes(&p->jogadores[j]);
        jogador_zera_ofertas(&p->jogadores[j]);
    }
    p->passes_seguidos = 0;

    if (mesa_todas_reveladas(&p->mesa)) {
        liquida(p);
    }
}

/* Registra um passe do jogador da vez; se todos passaram, a rodada acaba. */
static void conta_passe(Partida *p) {
    p->passes_seguidos++;
    if (p->passes_seguidos >= p->num_jogadores) {
        fim_de_rodada(p);
    }
}

/* Passa a vez para o próximo jogador (índice circular). Quem já fez 5 ações
 * passa automaticamente, o que pode encerrar a rodada. */
static void avanca_vez(Partida *p) {
    p->vez = (p->vez + 1) % p->num_jogadores;
    while (!p->encerrada && !jogador_pode_agir(&p->jogadores[p->vez])) {
        conta_passe(p);
        p->vez = (p->vez + 1) % p->num_jogadores;
    }
}

/* Fecha uma ação bem-sucedida do jogador da vez. */
static void conclui_acao(Partida *p) {
    jogador_registra_acao(&p->jogadores[p->vez]);
    p->passes_seguidos = 0;
    avanca_vez(p);
}

/* Registra uma jogada aceita na fila de replay. */
static void registra(Partida *p, TipoJogada tipo, TipoOferta oferta, int preco,
                     int id_oferta, int contraparte) {
    Jogada j;
    j.tipo = tipo;
    j.jogador = p->vez;
    j.rodada = partida_rodada(p);
    j.oferta = oferta;
    j.preco = preco;
    j.id_oferta = id_oferta;
    j.contraparte = contraparte;
    replay_adiciona(p->replay, j);
}

/* Checagens comuns a toda ação (não ao passe). */
static ResultadoAcao pode_agir(const Partida *p) {
    if (p->encerrada) {
        return ERRO_JOGO_ENCERRADO;
    }
    if (!jogador_pode_agir(&p->jogadores[p->vez])) {
        return ERRO_SEM_ACOES;
    }
    return ACAO_OK;
}

/* ---------- criação e liberação ---------- */

Partida *partida_cria(int num_jogadores, unsigned int semente) {
    Partida *p;
    int j;

    if (num_jogadores < MIN_JOGADORES || num_jogadores > MAX_JOGADORES) {
        return NULL;
    }
    p = malloc(sizeof(Partida));
    if (p == NULL) {
        return NULL;
    }
    p->mercado = mercado_cria();
    p->replay = replay_cria();
    if (p->mercado == NULL || p->replay == NULL) {
        mercado_libera(p->mercado);
        replay_libera(p->replay);
        free(p);
        return NULL;
    }
    p->semente = semente;

    /* A semente define o embaralhamento e as cartas vistas: com a mesma
     * semente, a partida se repete (base do replay e do salvamento). */
    srand(semente);
    baralho_cria(&p->baralho);
    baralho_embaralha(&p->baralho);
    if (!mesa_cria(&p->mesa, &p->baralho)) {
        partida_libera(p);   /* baralho sem 8 cartas: não dá para montar a mesa */
        return NULL;
    }
    mesa_distribui_vistas(&p->mesa, num_jogadores);

    p->num_jogadores = num_jogadores;
    for (j = 0; j < num_jogadores; j++) {
        jogador_inicia(&p->jogadores[j], j);
    }
    contratos_inicia(&p->contratos);
    p->vez = 0;
    p->passes_seguidos = 0;
    p->encerrada = 0;
    return p;
}

void partida_libera(Partida *p) {
    if (p == NULL) {
        return;
    }
    mercado_libera(p->mercado);
    replay_libera(p->replay);
    free(p);
}

/* ---------- ações ---------- */

ResultadoAcao partida_ofertar(Partida *p, TipoOferta tipo, int preco) {
    Jogador *eu;
    ResultadoAcao r = pode_agir(p);

    if (r != ACAO_OK) {
        return r;
    }
    eu = &p->jogadores[p->vez];
    if (preco < PRECO_MIN || preco > PRECO_MAX) {
        return ERRO_PRECO_INVALIDO;
    }
    if (!jogador_tem_espaco(eu)) {
        return ERRO_LIMITE_CONTRATOS;
    }
    if (mercado_adiciona(p->mercado, eu->id, tipo, preco) < 0) {
        return ERRO_MEMORIA;
    }
    jogador_abre_oferta(eu);
    registra(p, JOGADA_OFERTA, tipo, preco, -1, -1);
    conclui_acao(p);
    return ACAO_OK;
}

ResultadoAcao partida_aceitar(Partida *p, int id_oferta) {
    Oferta o;
    Jogador *eu, *dono;
    int comprador, vendedor, id_contrato;
    ResultadoAcao r = pode_agir(p);

    if (r != ACAO_OK) {
        return r;
    }
    eu = &p->jogadores[p->vez];
    if (!mercado_busca(p->mercado, id_oferta, &o)) {
        return ERRO_OFERTA_INEXISTENTE;
    }
    if (o.jogador == eu->id) {
        return ERRO_PROPRIA_OFERTA;
    }
    /* Quem aceita ganha um contrato novo, então precisa ter espaço.
     * O dono troca uma oferta aberta por um contrato: o total dele não muda. */
    if (!jogador_tem_espaco(eu) || contratos_total(&p->contratos) >= MAX_CONTRATOS) {
        return ERRO_LIMITE_CONTRATOS;
    }

    /* Se a oferta era de venda, quem aceita compra; se era de compra, vende. */
    if (o.tipo == OFERTA_VENDA) {
        comprador = eu->id;
        vendedor = o.jogador;
    } else {
        comprador = o.jogador;
        vendedor = eu->id;
    }

    mercado_remove(p->mercado, id_oferta, NULL);
    id_contrato = contratos_cria(&p->contratos, comprador, vendedor, o.preco);
    dono = &p->jogadores[o.jogador];
    jogador_fecha_oferta(dono);
    jogador_adiciona_contrato(dono, id_contrato);
    jogador_adiciona_contrato(eu, id_contrato);

    registra(p, JOGADA_ACEITE, o.tipo, o.preco, id_oferta, o.jogador);
    conclui_acao(p);
    return ACAO_OK;
}

ResultadoAcao partida_cancelar(Partida *p, int id_oferta) {
    Oferta o;
    ResultadoAcao r = pode_agir(p);

    if (r != ACAO_OK) {
        return r;
    }
    if (!mercado_busca(p->mercado, id_oferta, &o)) {
        return ERRO_OFERTA_INEXISTENTE;
    }
    if (o.jogador != p->vez) {
        return ERRO_OFERTA_DE_OUTRO;
    }
    mercado_remove(p->mercado, id_oferta, NULL);
    jogador_fecha_oferta(&p->jogadores[p->vez]);
    registra(p, JOGADA_CANCELA, o.tipo, o.preco, id_oferta, -1);
    conclui_acao(p);
    return ACAO_OK;
}

ResultadoAcao partida_passar(Partida *p) {
    if (p->encerrada) {
        return ERRO_JOGO_ENCERRADO;
    }
    registra(p, JOGADA_PASSE, OFERTA_COMPRA, 0, -1, -1);
    conta_passe(p);
    if (!p->encerrada) {
        avanca_vez(p);
    }
    return ACAO_OK;
}

/* ---------- consultas ---------- */

int partida_vez(const Partida *p) { return p->vez; }
int partida_num_jogadores(const Partida *p) { return p->num_jogadores; }
int partida_encerrada(const Partida *p) { return p->encerrada; }
int partida_passes_seguidos(const Partida *p) { return p->passes_seguidos; }
const Mesa *partida_mesa(const Partida *p) { return &p->mesa; }
const Mercado *partida_mercado(const Partida *p) { return p->mercado; }
const ListaContratos *partida_contratos(const Partida *p) { return &p->contratos; }

int partida_rodada(const Partida *p) {
    int r = mesa_num_reveladas(&p->mesa) + 1;
    return (r > MESA_TAM) ? MESA_TAM : r;
}

const Jogador *partida_jogador(const Partida *p, int id) {
    if (id < 0 || id >= p->num_jogadores) {
        return NULL;
    }
    return &p->jogadores[id];
}

int partida_vencedores(const Partida *p, int ids[MAX_JOGADORES]) {
    int j, melhor = p->jogadores[0].pontos, n = 0;

    for (j = 1; j < p->num_jogadores; j++) {
        if (p->jogadores[j].pontos > melhor) {
            melhor = p->jogadores[j].pontos;
        }
    }
    for (j = 0; j < p->num_jogadores; j++) {
        if (p->jogadores[j].pontos == melhor) {
            ids[n++] = j;
        }
    }
    return n;
}

int partida_classificacao(const Partida *p, int ordem[MAX_JOGADORES]) {
    int pontos[MAX_JOGADORES], j;
    for (j = 0; j < p->num_jogadores; j++) {
        pontos[j] = p->jogadores[j].pontos;
    }
    ordena_por_pontos(pontos, NULL, p->num_jogadores, ordem);   /* Insertion Sort */
    return p->num_jogadores;
}

int partida_posicao(const Partida *p, int id) {
    int j, posicao = 1;
    for (j = 0; j < p->num_jogadores; j++) {
        if (p->jogadores[j].pontos > p->jogadores[id].pontos) {
            posicao++;
        }
    }
    return posicao;
}

unsigned int partida_semente(const Partida *p) {
    return p->semente;
}

const Replay *partida_replay(const Partida *p) {
    return p->replay;
}

ResultadoAcao partida_aplica(Partida *p, const Jogada *j) {
    if (p->encerrada) {
        return ERRO_JOGO_ENCERRADO;
    }
    if (j->jogador != p->vez) {
        return ERRO_JOGADA_INVALIDA;   /* a ordem das jogadas não bate */
    }
    switch (j->tipo) {
        case JOGADA_OFERTA:  return partida_ofertar(p, j->oferta, j->preco);
        case JOGADA_ACEITE:  return partida_aceitar(p, j->id_oferta);
        case JOGADA_CANCELA: return partida_cancelar(p, j->id_oferta);
        case JOGADA_PASSE:   return partida_passar(p);
    }
    return ERRO_JOGADA_INVALIDA;
}

Partida *partida_reconstroi(int num_jogadores, unsigned int semente,
                            const Replay *r, int passos) {
    Partida *p = partida_cria(num_jogadores, semente);
    Jogada *jogadas;
    int i, n;

    if (p == NULL) {
        return NULL;
    }
    if (passos > replay_total(r)) {
        passos = replay_total(r);
    }
    if (passos <= 0) {
        return p;
    }
    /* copia a fila para um vetor e reaplica as jogadas em ordem */
    jogadas = malloc(passos * sizeof(Jogada));
    if (jogadas == NULL) {
        partida_libera(p);
        return NULL;
    }
    n = replay_copia(r, jogadas, passos);
    for (i = 0; i < n; i++) {
        if (partida_aplica(p, &jogadas[i]) != ACAO_OK) {
            free(jogadas);
            partida_libera(p);
            return NULL;   /* jogada impossível: dados corrompidos */
        }
    }
    free(jogadas);
    return p;
}

const char *partida_mensagem(ResultadoAcao r) {
    switch (r) {
        case ACAO_OK:                 return "Feito.";
        case ERRO_JOGO_ENCERRADO:     return "O jogo ja acabou.";
        case ERRO_SEM_ACOES:          return "Voce ja fez 5 acoes nesta rodada.";
        case ERRO_PRECO_INVALIDO:     return "Preco invalido: use um valor de 8 a 80.";
        case ERRO_LIMITE_CONTRATOS:   return "Limite atingido: no maximo 5 entre contratos e ofertas abertas.";
        case ERRO_OFERTA_INEXISTENTE: return "Nao existe oferta com esse numero.";
        case ERRO_PROPRIA_OFERTA:     return "Voce nao pode aceitar a sua propria oferta.";
        case ERRO_OFERTA_DE_OUTRO:    return "So e possivel cancelar ofertas suas.";
        case ERRO_MEMORIA:            return "Erro: memoria insuficiente.";
        case ERRO_JOGADA_INVALIDA:    return "Jogada invalida para este ponto da partida.";
    }
    return "Erro desconhecido.";
}
