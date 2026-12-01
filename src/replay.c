/* replay.c - implementação do TAD Replay (fila encadeada) */
#include <stdio.h>
#include <stdlib.h>
#include "replay.h"

typedef struct no_jogada {
    Jogada jogada;
    struct no_jogada *prox;
} NoJogada;

struct replay {
    NoJogada *inicio;   /* primeira jogada (a mais antiga) */
    NoJogada *fim;      /* última jogada: permite enfileirar em O(1) */
    int total;
};

Replay *replay_cria(void) {
    Replay *r = malloc(sizeof(Replay));
    if (r == NULL) {
        return NULL;
    }
    r->inicio = NULL;
    r->fim = NULL;
    r->total = 0;
    return r;
}

void replay_libera(Replay *r) {
    NoJogada *n, *prox;
    if (r == NULL) {
        return;
    }
    for (n = r->inicio; n != NULL; n = prox) {
        prox = n->prox;   /* guarda o próximo ANTES de liberar o atual */
        free(n);
    }
    free(r);
}

int replay_adiciona(Replay *r, Jogada j) {
    NoJogada *novo = malloc(sizeof(NoJogada));
    if (novo == NULL) {
        return 0;
    }
    novo->jogada = j;
    novo->prox = NULL;
    if (r->fim == NULL) {
        r->inicio = novo;      /* fila vazia: o novo é o primeiro e o último */
    } else {
        r->fim->prox = novo;   /* liga depois do último */
    }
    r->fim = novo;
    r->total++;
    return 1;
}

int replay_total(const Replay *r) {
    return r->total;
}

int replay_jogada(const Replay *r, int i, Jogada *saida) {
    const NoJogada *n = r->inicio;
    if (i < 0 || i >= r->total) {
        return 0;
    }
    while (i > 0) {   /* anda i nós a partir do início */
        n = n->prox;
        i--;
    }
    *saida = n->jogada;
    return 1;
}

int replay_copia(const Replay *r, Jogada *vetor, int max) {
    const NoJogada *n;
    int total = 0;
    for (n = r->inicio; n != NULL && total < max; n = n->prox) {
        vetor[total++] = n->jogada;
    }
    return total;
}

void replay_descreve(const Jogada *j, const char *nome_jogador, const char *nome_contraparte,
                     int eh_computador, char *texto, int tam) {
    char quem[64];
    snprintf(quem, sizeof(quem), "%s%s", nome_jogador, eh_computador ? " (computador)" : "");
    switch (j->tipo) {
        case JOGADA_OFERTA:
            snprintf(texto, tam, "%s ofertou %s a %d.", quem,
                     j->oferta == OFERTA_COMPRA ? "COMPRA" : "VENDA", j->preco);
            break;
        case JOGADA_ACEITE:
            snprintf(texto, tam, "%s %s %s por %d.", quem,
                     j->oferta == OFERTA_VENDA ? "comprou de" : "vendeu para",
                     nome_contraparte, j->preco);
            break;
        case JOGADA_CANCELA:
            snprintf(texto, tam, "%s cancelou a oferta #%d.", quem, j->id_oferta);
            break;
        case JOGADA_PASSE:
            snprintf(texto, tam, "%s passou.", quem);
            break;
    }
}
