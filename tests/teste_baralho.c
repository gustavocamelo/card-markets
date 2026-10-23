/* teste_baralho.c - testes do TAD Baralho */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include "baralho.h"

int main(void) {
    Baralho b;
    int contagem[CARTA_MAX + 1] = {0};
    int i, carta;

    srand(42);

    /* 1. Criar: 40 cartas */
    baralho_cria(&b);
    assert(baralho_tamanho(&b) == 40);

    /* 2. Embaralhar não muda a quantidade */
    baralho_embaralha(&b);
    assert(baralho_tamanho(&b) == 40);

    /* 3. Sortear tudo: 4 cartas de cada valor, baralho termina vazio */
    for (i = 0; i < BARALHO_TAM; i++) {
        carta = baralho_sorteia(&b);
        assert(carta >= CARTA_MIN && carta <= CARTA_MAX);
        contagem[carta]++;
    }
    for (i = CARTA_MIN; i <= CARTA_MAX; i++) {
        assert(contagem[i] == COPIAS_POR_VALOR);
    }
    assert(baralho_tamanho(&b) == 0);

    /* 4. Sortear de baralho vazio devolve -1 */
    assert(baralho_sorteia(&b) == -1);

    printf("teste_baralho: OK\n");
    return 0;
}
