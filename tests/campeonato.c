/* campeonato.c - compara os níveis dos bots em milhares de partidas
 *
 * Não é um teste de "passou/falhou": imprime uma tabela para o relatório.
 * Rode com:  make campeonato
 *
 * Dois formatos:
 *   1. Três jogadores, um de cada nível, trocando de lugar a cada partida
 *      (todas as 6 ordens possíveis), para o lugar na mesa não influenciar.
 *   2. Confrontos diretos com 4 jogadores: 2 de um nível contra 2 de outro.
 */
#include <stdio.h>
#include "bot.h"

#define PARTIDAS 6000

/* Joga uma partida só de bots. niveis[j] = nível do jogador j.
 * Soma os pontos de cada jogador em pontos[] e conta vitórias em vitorias[]. */
static void joga(int num, const NivelBot niveis[], unsigned int semente,
                 long pontos[], long vitorias[]) {
    Partida *p = partida_cria(num, semente);
    char d[128];
    int j, n, venc[MAX_JOGADORES];

    while (!partida_encerrada(p)) {
        bot_joga(p, niveis[partida_vez(p)], d, sizeof(d));
    }
    for (j = 0; j < num; j++) {
        pontos[niveis[j]] += partida_jogador(p, j)->pontos;
    }
    n = partida_vencedores(p, venc);
    if (n == 1) vitorias[niveis[venc[0]]]++;   /* empates não contam */
    partida_libera(p);
}

int main(void) {
    static const NivelBot ordens[6][3] = {
        {NIVEL_FACIL, NIVEL_MEDIO, NIVEL_DIFICIL}, {NIVEL_FACIL, NIVEL_DIFICIL, NIVEL_MEDIO},
        {NIVEL_MEDIO, NIVEL_FACIL, NIVEL_DIFICIL}, {NIVEL_MEDIO, NIVEL_DIFICIL, NIVEL_FACIL},
        {NIVEL_DIFICIL, NIVEL_FACIL, NIVEL_MEDIO}, {NIVEL_DIFICIL, NIVEL_MEDIO, NIVEL_FACIL},
    };
    static const NivelBot pares[3][2] = {
        {NIVEL_MEDIO, NIVEL_FACIL}, {NIVEL_DIFICIL, NIVEL_MEDIO}, {NIVEL_DIFICIL, NIVEL_FACIL},
    };
    static const char *nome[NUM_NIVEIS] = {"facil", "medio", "dificil"};  /* sem acento: terminal */
    long pontos[NUM_NIVEIS] = {0}, vitorias[NUM_NIVEIS] = {0};
    unsigned int s;
    int k, nv;

    printf("CAMPEONATO DE BOTS (%d partidas por formato)\n\n", PARTIDAS);

    /* 1. Um de cada nível */
    for (s = 1; s <= PARTIDAS; s++) {
        joga(3, ordens[s % 6], s, pontos, vitorias);
    }
    printf("1) Tres jogadores, um de cada nivel\n");
    printf("   nivel     pontos por partida   vitorias\n");
    for (nv = 0; nv < NUM_NIVEIS; nv++) {
        printf("   %-8s  %+18.2f   %6.1f%%\n", nome[nv],
               (double) pontos[nv] / PARTIDAS, 100.0 * vitorias[nv] / PARTIDAS);
    }

    /* 2. Confrontos diretos: 2 contra 2, alternando os lugares */
    printf("\n2) Confrontos diretos (4 jogadores: 2 de cada nivel)\n");
    for (k = 0; k < 3; k++) {
        long pt[NUM_NIVEIS] = {0}, vit[NUM_NIVEIS] = {0};
        NivelBot a = pares[k][0], b = pares[k][1];
        for (s = 1; s <= PARTIDAS; s++) {
            NivelBot n4[4];
            n4[0] = n4[2] = (s % 2) ? a : b;   /* troca os lados a cada partida */
            n4[1] = n4[3] = (s % 2) ? b : a;
            joga(4, n4, 100000 + s, pt, vit);
        }
        printf("   %-7s x %-7s:  %+.2f x %+.2f pontos por jogador por partida\n",
               nome[a], nome[b],
               (double) pt[a] / (2.0 * PARTIDAS), (double) pt[b] / (2.0 * PARTIDAS));
    }
    return 0;
}
