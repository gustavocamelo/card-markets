/* partida.c - implementação do TAD Partida */
#include <stdlib.h>
#include "partida.h"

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
    if (p->mercado == NULL) {
        free(p);
        return NULL;
    }

    srand(semente);
    baralho_cria(&p->baralho);
    baralho_embaralha(&p->baralho);
    mesa_cria(&p->mesa, &p->baralho);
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
    conclui_acao(p);
    return ACAO_OK;
}

ResultadoAcao partida_passar(Partida *p) {
    if (p->encerrada) {
        return ERRO_JOGO_ENCERRADO;
    }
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
    int i, j, atual;

    /* começa na ordem dos IDs: 0, 1, 2, 3 */
    for (i = 0; i < p->num_jogadores; i++) {
        ordem[i] = i;
    }

    /* Insertion Sort, como na aula: pega o jogador da posição i e o empurra
     * para a esquerda enquanto o vizinho tiver MENOS pontos que ele.
     * O "<" estrito é o que torna a ordenação estável: com pontos iguais,
     * ninguém passa na frente de quem já estava antes. */
    for (i = 1; i < p->num_jogadores; i++) {
        atual = ordem[i];
        j = i - 1;
        while (j >= 0 && p->jogadores[ordem[j]].pontos < p->jogadores[atual].pontos) {
            ordem[j + 1] = ordem[j];   /* desloca o de menos pontos para a direita */
            j--;
        }
        ordem[j + 1] = atual;          /* encaixa na posição certa */
    }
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
    }
    return "Erro desconhecido.";
}
