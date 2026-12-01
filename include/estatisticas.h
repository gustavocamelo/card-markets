/* estatisticas.h - destaques do fim da partida
 *
 * Calculados a partir do vetor de contratos e da fila de jogadas (Replay):
 *   - melhor negócio: o contrato que deu mais pontos a alguém;
 *   - pior negócio: o contrato que fez alguém perder mais pontos;
 *   - quem mais negociou: quem fechou mais contratos;
 *   - quem mais ofertou: quem colocou mais ofertas no mercado.
 * Tudo em O(c + j), com c contratos e j jogadas.
 */
#ifndef ESTATISTICAS_H
#define ESTATISTICAS_H

#include "partida.h"

#define SEM_DESTAQUE -1

typedef struct {
    int contratos;                 /* total de contratos fechados */
    int jogadas;                   /* total de jogadas registradas */

    int melhor_jogador;            /* SEM_DESTAQUE se não houve contratos */
    int melhor_resultado;          /* pontos que ele ganhou nesse contrato */
    int melhor_contrato;           /* ID do contrato */

    int pior_jogador;
    int pior_resultado;            /* pontos (negativos) que ele perdeu */
    int pior_contrato;

    int mais_negociou;             /* SEM_DESTAQUE se ninguém fechou contrato ou houve empate */
    int contratos_de[MAX_JOGADORES];

    int mais_ofertou;              /* SEM_DESTAQUE se ninguém ofertou ou houve empate */
    int ofertas_de[MAX_JOGADORES];
} Estatisticas;

/* Calcula os destaques de uma partida encerrada. */
Estatisticas estatisticas_calcula(const Partida *p);

#endif
