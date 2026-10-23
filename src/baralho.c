/* baralho.c - implementação do TAD Baralho (pilha em vetor) */
#include <stdlib.h>
#include "baralho.h"

void baralho_cria(Baralho *b) {
    int valor, copia;
    b->topo = 0;
    /* Empilha 4 cartas de cada valor: 1,1,1,1,2,2,2,2,...,10 */
    for (valor = CARTA_MIN; valor <= CARTA_MAX; valor++) {
        for (copia = 0; copia < COPIAS_POR_VALOR; copia++) {
            b->cartas[b->topo] = valor;
            b->topo++;
        }
    }
}

void baralho_embaralha(Baralho *b) {
    int i, j, aux;
    /* Fisher-Yates: percorre de trás para frente e troca cada posição i
     * com uma posição sorteada entre 0 e i. Toda ordem tem a mesma chance. */
    for (i = b->topo - 1; i > 0; i--) {
        j = rand() % (i + 1);
        aux = b->cartas[i];
        b->cartas[i] = b->cartas[j];
        b->cartas[j] = aux;
    }
}

int baralho_sorteia(Baralho *b) {
    if (b->topo == 0) {
        return -1; /* pilha vazia */
    }
    b->topo--;                 /* desempilha */
    return b->cartas[b->topo]; /* devolve a carta que estava no topo */
}

int baralho_tamanho(const Baralho *b) {
    return b->topo;
}
