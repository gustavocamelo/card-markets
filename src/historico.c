/* historico.c - implementação do TAD Historico (fila circular em vetor) */
#include <stddef.h>
#include <string.h>
#include "historico.h"

void historico_inicia(Historico *h) {
    h->inicio = 0;
    h->total = 0;
}

void historico_adiciona(Historico *h, const char *texto) {
    /* posição logo depois da última jogada, "dando a volta" no vetor */
    int fim = (h->inicio + h->total) % HISTORICO_CAP;

    strncpy(h->linhas[fim], texto, HISTORICO_TAM_LINHA - 1);
    h->linhas[fim][HISTORICO_TAM_LINHA - 1] = '\0';

    if (h->total < HISTORICO_CAP) {
        h->total++;                                  /* ainda havia espaço */
    } else {
        h->inicio = (h->inicio + 1) % HISTORICO_CAP; /* cheia: a mais antiga sai */
    }
}

int historico_total(const Historico *h) {
    return h->total;
}

const char *historico_linha(const Historico *h, int i) {
    if (i < 0 || i >= h->total) {
        return NULL;
    }
    return h->linhas[(h->inicio + i) % HISTORICO_CAP];
}

const char *historico_recente(const Historico *h, int i) {
    return historico_linha(h, h->total - 1 - i);
}
