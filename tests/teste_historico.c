/* teste_historico.c - testes do TAD Historico (fila circular) */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "historico.h"

int main(void) {
    Historico h;
    char s[16], longo[300];
    int i;

    /* 1. Começa vazio */
    historico_inicia(&h);
    assert(historico_total(&h) == 0);
    assert(historico_linha(&h, 0) == NULL);
    assert(historico_recente(&h, 0) == NULL);

    /* 2. Enfileira sem encher: ordem de chegada preservada */
    historico_adiciona(&h, "A");
    historico_adiciona(&h, "B");
    historico_adiciona(&h, "C");
    assert(historico_total(&h) == 3);
    assert(strcmp(historico_linha(&h, 0), "A") == 0);
    assert(strcmp(historico_linha(&h, 2), "C") == 0);
    assert(strcmp(historico_recente(&h, 0), "C") == 0);
    assert(strcmp(historico_recente(&h, 2), "A") == 0);
    assert(historico_linha(&h, 3) == NULL);
    assert(historico_linha(&h, -1) == NULL);

    /* 3. Passa da capacidade: as mais antigas saem, o total para no máximo */
    historico_inicia(&h);
    for (i = 0; i < HISTORICO_CAP + 3; i++) {
        sprintf(s, "jogada %d", i);
        historico_adiciona(&h, s);
    }
    assert(historico_total(&h) == HISTORICO_CAP);
    sprintf(s, "jogada %d", 3);                          /* 0, 1 e 2 saíram */
    assert(strcmp(historico_linha(&h, 0), s) == 0);
    sprintf(s, "jogada %d", HISTORICO_CAP + 2);           /* a última que entrou */
    assert(strcmp(historico_recente(&h, 0), s) == 0);

    /* 4. Texto longo é cortado, sem estourar o vetor */
    memset(longo, 'x', sizeof(longo) - 1);
    longo[sizeof(longo) - 1] = '\0';
    historico_adiciona(&h, longo);
    assert(strlen(historico_recente(&h, 0)) == HISTORICO_TAM_LINHA - 1);

    printf("teste_historico: OK\n");
    return 0;
}
