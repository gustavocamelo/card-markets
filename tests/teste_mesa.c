/* teste_mesa.c - testes do TAD Mesa */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include "mesa.h"

/* Conta quantas cartas da mesa o jogador viu em segredo */
static int vistas_por(const Mesa *m, int jogador) {
    int i, n = 0;
    for (i = 0; i < MESA_TAM; i++) {
        if (m->pos[i].visto_por == jogador) n++;
    }
    return n;
}

static void testa_distribuicao(int num_jogadores) {
    Baralho b;
    Mesa m;
    int j, sem_dono = 0, i;

    baralho_cria(&b);
    baralho_embaralha(&b);
    assert(mesa_cria(&m, &b) == 1);
    assert(baralho_tamanho(&b) == BARALHO_TAM - MESA_TAM);

    mesa_distribui_vistas(&m, num_jogadores);
    for (j = 0; j < num_jogadores; j++) {
        assert(vistas_por(&m, j) == CARTAS_VISTAS);
    }
    for (i = 0; i < MESA_TAM; i++) {
        if (m.pos[i].visto_por == NINGUEM) sem_dono++;
    }
    /* 4 jogadores: 0 sem dono; 3 jogadores: 2 sem dono */
    assert(sem_dono == MESA_TAM - num_jogadores * CARTAS_VISTAS);
}

int main(void) {
    Baralho b;
    Mesa m;
    int i, soma = 0, jogador0;

    srand(7);

    /* 1. Distribuição das cartas vistas com 3 e com 4 jogadores */
    testa_distribuicao(3);
    testa_distribuicao(4);

    /* 2. Soma, revelação e visibilidade */
    baralho_cria(&b);
    baralho_embaralha(&b);
    mesa_cria(&m, &b);
    mesa_distribui_vistas(&m, 4);
    for (i = 0; i < MESA_TAM; i++) {
        soma += m.pos[i].valor;
    }
    assert(mesa_soma(&m) == soma);
    assert(mesa_soma(&m) >= 8 && mesa_soma(&m) <= 80);

    /* Uma carta vista pelo jogador 0 é visível só para ele antes da revelação */
    jogador0 = -1;
    for (i = 0; i < MESA_TAM; i++) {
        if (m.pos[i].visto_por == 0) { jogador0 = i; break; }
    }
    assert(mesa_visivel_para(&m, jogador0, 0) == 1);
    assert(mesa_visivel_para(&m, jogador0, 1) == 0);

    /* Revela na ordem 0..7 e depois devolve -1 */
    for (i = 0; i < MESA_TAM; i++) {
        assert(mesa_todas_reveladas(&m) == 0);
        assert(mesa_revela_proxima(&m) == m.pos[i].valor);
        assert(mesa_num_reveladas(&m) == i + 1);
    }
    assert(mesa_todas_reveladas(&m) == 1);
    assert(mesa_revela_proxima(&m) == -1);
    /* Depois de revelada, a carta é visível para todos */
    assert(mesa_visivel_para(&m, jogador0, 1) == 1);

    printf("teste_mesa: OK\n");
    return 0;
}
