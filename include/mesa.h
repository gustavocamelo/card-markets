/* mesa.h - interface do TAD Mesa
 *
 * A mesa guarda as 8 cartas viradas para baixo, cuja soma é o valor final
 * dos contratos. Estrutura: VETOR de 8 posições (PosicaoMesa).
 * Escolhemos vetor e não pilha porque, no início, os jogadores precisam ver
 * cartas em posições arbitrárias, o que exige acesso direto a qualquer posição.
 *
 * As cartas são reveladas na ordem da fileira: posição 0, depois 1, ..., até 7.
 */
#ifndef MESA_H
#define MESA_H

#include "baralho.h"

#define MESA_TAM          8   /* cartas na mesa */
#define CARTAS_VISTAS     2   /* cartas que cada jogador vê em segredo */
#define NINGUEM          -1   /* valor de visto_por quando ninguém viu a carta */
#define VISAO_PUBLICA    99   /* "jogador" que só vê as cartas reveladas */

/* Estado de uma posição da mesa. "Revelada" e "visto_por" ficam aqui e não na
 * carta, porque são o estado da carta NAQUELA posição (decisão da Fase 1). */
typedef struct {
    int valor;      /* valor da carta, de 1 a 10 */
    int revelada;   /* 1 se já foi revelada a todos, 0 se ainda está virada */
    int visto_por;  /* ID do jogador que viu a carta em segredo, ou NINGUEM */
} PosicaoMesa;

typedef struct {
    PosicaoMesa pos[MESA_TAM];
    int reveladas;  /* quantas cartas já foram reveladas (= próxima posição) */
} Mesa;

/* Retira 8 cartas do baralho e coloca na mesa, todas viradas.
 * Saída: 1 se deu certo, 0 se o baralho não tinha 8 cartas. */
int mesa_cria(Mesa *m, Baralho *b);

/* Sorteia, sem repetir, 2 cartas para cada jogador ver em segredo.
 * Entrada: número de jogadores (3 ou 4). Com 3 jogadores, 2 cartas ficam
 * sem dono. Usa rand(). */
void mesa_distribui_vistas(Mesa *m, int num_jogadores);

/* Revela a próxima carta da fileira. O(1).
 * Saída: o valor revelado, ou -1 se todas já foram reveladas. */
int mesa_revela_proxima(Mesa *m);

/* Saída: 1 se as 8 cartas já foram reveladas, 0 caso contrário. */
int mesa_todas_reveladas(const Mesa *m);

/* Saída: quantas cartas já foram reveladas (0 a 8). */
int mesa_num_reveladas(const Mesa *m);

/* Saída: a soma das 8 cartas, que é o valor final de cada contrato. O(n). */
int mesa_soma(const Mesa *m);

/* Saída: 1 se o jogador pode ver a carta da posição (já revelada ou vista
 * por ele em segredo), 0 caso contrário. */
int mesa_visivel_para(const Mesa *m, int posicao, int jogador);

/* O que um jogador consegue deduzir sobre a soma, usando só as cartas que
 * ele pode ver (as reveladas e as que viu em segredo). */
typedef struct {
    int conhecidas;      /* quantas cartas da mesa ele conhece */
    int soma_conhecida;  /* soma dessas cartas */
    float media;         /* soma esperada: conhecidas + média do que sobra no baralho */
    int minimo, maximo;  /* menor e maior soma ainda possíveis */
} Estimativa;

/* Calcula a estimativa da soma do ponto de vista de um jogador.
 * Cada carta desconhecida pode ser qualquer carta que ainda não apareceu
 * para ele, então o valor esperado de cada uma é a média das cartas que
 * restam no baralho (descontadas as que ele já conhece). O(n). */
Estimativa mesa_estimativa(const Mesa *m, int jogador);

#endif
