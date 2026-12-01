/* ordenacao.c - Insertion Sort estável dos jogadores por pontos */
#include <stddef.h>
#include "ordenacao.h"

/* 1 se o jogador a deve ficar ANTES do jogador b */
static int vem_antes(const int pontos[], const int desempate[], int a, int b) {
    if (pontos[a] != pontos[b]) {
        return pontos[a] > pontos[b];
    }
    if (desempate != NULL && desempate[a] != desempate[b]) {
        return desempate[a] > desempate[b];
    }
    return 0;   /* empate total: não troca (é isso que torna a ordenação estável) */
}

void ordena_por_pontos(const int pontos[], const int desempate[], int n, int ordem[]) {
    int i, j, atual;

    for (i = 0; i < n; i++) {
        ordem[i] = i;                 /* começa na ordem dos índices */
    }
    /* Insertion Sort: pega o elemento da posição i e o empurra para a
     * esquerda enquanto ele deve vir antes do vizinho. */
    for (i = 1; i < n; i++) {
        atual = ordem[i];
        j = i - 1;
        while (j >= 0 && vem_antes(pontos, desempate, atual, ordem[j])) {
            ordem[j + 1] = ordem[j];  /* desloca o vizinho para a direita */
            j--;
        }
        ordem[j + 1] = atual;         /* encaixa na posição certa */
    }
}
