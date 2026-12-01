/* sessao.c - implementação do TAD Sessao (placar acumulado) */
#include "sessao.h"
#include "ordenacao.h"

void sessao_inicia(Sessao *s, int num_jogadores, const int lugar[]) {
    int j;
    s->num_jogadores = num_jogadores;
    s->partidas = 0;
    for (j = 0; j < MAX_JOGADORES; j++) {
        s->lugar[j] = (j < num_jogadores) ? lugar[j] : LUGAR_HUMANO;
        s->pontos[j] = 0;
        s->vitorias[j] = 0;
    }
}

int sessao_registra(Sessao *s, const Partida *p) {
    int venc[MAX_JOGADORES], n, j;
    if (!partida_encerrada(p)) {
        return 0;
    }
    for (j = 0; j < s->num_jogadores; j++) {
        s->pontos[j] += partida_jogador(p, j)->pontos;
    }
    n = partida_vencedores(p, venc);
    for (j = 0; j < n; j++) {
        s->vitorias[venc[j]]++;
    }
    s->partidas++;
    return 1;
}

void sessao_classificacao(const Sessao *s, int ordem[MAX_JOGADORES]) {
    ordena_por_pontos(s->pontos, s->vitorias, s->num_jogadores, ordem);
}
