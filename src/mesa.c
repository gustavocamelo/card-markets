/* mesa.c - implementação do TAD Mesa (vetor de 8 posições) */
#include <stdlib.h>
#include "mesa.h"

int mesa_cria(Mesa *m, Baralho *b) {
    int i;
    if (baralho_tamanho(b) < MESA_TAM) {
        return 0;
    }
    for (i = 0; i < MESA_TAM; i++) {
        m->pos[i].valor = baralho_sorteia(b);
        m->pos[i].revelada = 0;
        m->pos[i].visto_por = NINGUEM;
    }
    m->reveladas = 0;
    return 1;
}

void mesa_distribui_vistas(Mesa *m, int num_jogadores) {
    int ordem[MESA_TAM];
    int i, j, aux, jogador;

    /* Embaralha os índices 0..7 e entrega 2 seguidos para cada jogador.
     * Assim nenhuma carta é vista por dois jogadores. */
    for (i = 0; i < MESA_TAM; i++) {
        ordem[i] = i;
    }
    for (i = MESA_TAM - 1; i > 0; i--) {
        j = rand() % (i + 1);
        aux = ordem[i];
        ordem[i] = ordem[j];
        ordem[j] = aux;
    }
    for (jogador = 0; jogador < num_jogadores; jogador++) {
        for (i = 0; i < CARTAS_VISTAS; i++) {
            m->pos[ordem[jogador * CARTAS_VISTAS + i]].visto_por = jogador;
        }
    }
}

int mesa_revela_proxima(Mesa *m) {
    PosicaoMesa *p;
    if (m->reveladas >= MESA_TAM) {
        return -1;
    }
    p = &m->pos[m->reveladas];
    p->revelada = 1;
    m->reveladas++;
    return p->valor;
}

int mesa_todas_reveladas(const Mesa *m) {
    return m->reveladas == MESA_TAM;
}

int mesa_num_reveladas(const Mesa *m) {
    return m->reveladas;
}

int mesa_soma(const Mesa *m) {
    int i, soma = 0;
    for (i = 0; i < MESA_TAM; i++) {
        soma += m->pos[i].valor;
    }
    return soma;
}

int mesa_visivel_para(const Mesa *m, int posicao, int jogador) {
    const PosicaoMesa *p = &m->pos[posicao];
    return p->revelada || p->visto_por == jogador;
}
