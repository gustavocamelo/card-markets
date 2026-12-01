/* sessao.h - interface do TAD Sessao (placar acumulado)
 *
 * Uma sessão é uma sequência de partidas com a mesma mesa: os mesmos
 * lugares, cada um ocupado por um humano ou por um computador de certo
 * nível. A sessão soma os pontos e conta as vitórias de cada lugar.
 *
 * Estrutura: vetores paralelos indexados pelo ID do jogador (0 a 3).
 */
#ifndef SESSAO_H
#define SESSAO_H

#include "partida.h"

#define LUGAR_HUMANO -1   /* lugar[j] = -1: humano; 0, 1, 2: nível do computador */

typedef struct {
    int num_jogadores;
    int lugar[MAX_JOGADORES];     /* quem ocupa cada lugar */
    int pontos[MAX_JOGADORES];    /* pontos somados de todas as partidas */
    int vitorias[MAX_JOGADORES];  /* partidas vencidas (empate conta para todos os empatados) */
    int partidas;                 /* partidas terminadas na sessão */
} Sessao;

/* Começa uma sessão nova, com o placar zerado. */
void sessao_inicia(Sessao *s, int num_jogadores, const int lugar[]);

/* Soma ao placar o resultado de uma partida encerrada. Saída: 1 se somou,
 * 0 se a partida ainda não acabou. */
int sessao_registra(Sessao *s, const Partida *p);

/* Classificação acumulada: ordem[] recebe os IDs do maior para o menor
 * número de pontos; empate em pontos é desempatado pelas vitórias.
 * Usa o Insertion Sort de ordenacao.h. */
void sessao_classificacao(const Sessao *s, int ordem[MAX_JOGADORES]);

#endif
