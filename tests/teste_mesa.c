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

    /* 3. Estimativa da soma */
    {
        Baralho b2;
        Mesa m2;
        Estimativa e;
        baralho_cria(&b2);
        baralho_embaralha(&b2);
        mesa_cria(&m2, &b2);
        mesa_distribui_vistas(&m2, 4);

        /* jogador 0 conhece 2 cartas: a soma real está entre o mínimo e o máximo */
        e = mesa_estimativa(&m2, 0);
        assert(e.conhecidas == 2);
        assert(e.minimo <= mesa_soma(&m2) && mesa_soma(&m2) <= e.maximo);
        assert(e.minimo <= e.media && e.media <= e.maximo);

        /* sem conhecer nada (99 não é jogador): média = 8 x 5,5 = 44.
         * Como só há 4 cartas de cada valor, o mínimo é 1+1+1+1+2+2+2+2 = 12
         * e o máximo é 10+10+10+10+9+9+9+9 = 76 */
        e = mesa_estimativa(&m2, 99);
        assert(e.conhecidas == 0 && e.minimo == 12 && e.maximo == 76);
        assert(e.media > 43.99f && e.media < 44.01f);

        /* com tudo revelado, a estimativa é exata */
        while (!mesa_todas_reveladas(&m2)) mesa_revela_proxima(&m2);
        e = mesa_estimativa(&m2, 1);
        assert(e.conhecidas == MESA_TAM);
        assert(e.minimo == mesa_soma(&m2) && e.maximo == mesa_soma(&m2));
        assert((int) (e.media + 0.5f) == mesa_soma(&m2));
    }

    printf("teste_mesa: OK\n");
    return 0;
}
