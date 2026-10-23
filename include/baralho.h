/* baralho.h - interface do TAD Baralho
 *
 * O baralho tem 40 cartas: 4 de cada valor, de 1 a 10.
 * Estrutura: PILHA implementada em vetor. Depois de embaralhado, o baralho
 * só é usado para retirar a carta do topo, que é o comportamento de uma pilha.
 */
#ifndef BARALHO_H
#define BARALHO_H

#define BARALHO_TAM      40   /* total de cartas */
#define CARTA_MIN         1   /* menor valor de carta */
#define CARTA_MAX        10   /* maior valor de carta */
#define COPIAS_POR_VALOR  4   /* cartas de cada valor */

typedef struct {
    int cartas[BARALHO_TAM]; /* valores das cartas; o topo é cartas[topo - 1] */
    int topo;                /* quantas cartas ainda estão na pilha */
} Baralho;

/* Monta o baralho completo e ordenado (4 cartas de cada valor).
 * Entrada: ponteiro para um Baralho. Efeito: o baralho fica com 40 cartas. */
void baralho_cria(Baralho *b);

/* Embaralha as cartas que ainda estão na pilha (algoritmo de Fisher-Yates).
 * Usa rand(), então a semente deve ser definida antes com srand(). O(n). */
void baralho_embaralha(Baralho *b);

/* Retira a carta do topo da pilha (pop). O(1).
 * Saída: o valor da carta, ou -1 se o baralho estiver vazio. */
int baralho_sorteia(Baralho *b);

/* Saída: quantas cartas ainda restam no baralho. */
int baralho_tamanho(const Baralho *b);

#endif
