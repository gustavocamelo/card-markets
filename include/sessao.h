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
#define SESSAO_TAM_NOME 24  /* bytes do nome, contando o '\0' (acentos ocupam 2 bytes) */

typedef struct {
    int num_jogadores;
    int lugar[MAX_JOGADORES];     /* quem ocupa cada lugar */
    int pontos[MAX_JOGADORES];    /* pontos somados de todas as partidas */
    int vitorias[MAX_JOGADORES];  /* partidas vencidas (empate conta para todos os empatados) */
    int partidas;                 /* partidas terminadas na sessão */
    char nome[MAX_JOGADORES][SESSAO_TAM_NOME];  /* "Jogador 1"... ou o nome digitado */
} Sessao;

/* Começa uma sessão nova, com o placar zerado. */
void sessao_inicia(Sessao *s, int num_jogadores, const int lugar[]);

/* Troca o nome de um jogador. Tira espaços das pontas e quebras de linha e
 * corta o que passar do tamanho, sem quebrar letras acentuadas. Nome vazio
 * volta a ser "Jogador N". */
void sessao_define_nome(Sessao *s, int jogador, const char *nome);

/* Descreve uma jogada com os nomes da sessão (ver replay_descreve). */
void sessao_descreve(const Sessao *s, const Jogada *j, char *texto, int tam);

/* Soma ao placar o resultado de uma partida encerrada. Saída: 1 se somou,
 * 0 se a partida ainda não acabou. */
int sessao_registra(Sessao *s, const Partida *p);

/* Classificação acumulada: ordem[] recebe os IDs do maior para o menor
 * número de pontos; empate em pontos é desempatado pelas vitórias.
 * Usa o Insertion Sort de ordenacao.h. */
void sessao_classificacao(const Sessao *s, int ordem[MAX_JOGADORES]);

#endif
