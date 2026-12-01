/* replay.h - interface do TAD Replay
 *
 * Guarda TODAS as jogadas de uma partida, na ordem em que aconteceram.
 * Serve para três coisas:
 *   - rever a partida no fim (replay);
 *   - salvar a partida num arquivo e continuar depois;
 *   - recriar a partida em qualquer ponto, reaplicando as jogadas.
 *
 * Estrutura: FILA ENCADEADA, com ponteiros para o início e para o fim.
 *   - enfileirar no fim é O(1), porque o ponteiro "fim" evita percorrer a lista;
 *   - percorrer do início ao fim mantém a ordem de chegada (FIFO);
 *   - não há limite de tamanho: cada jogada é um nó alocado com malloc.
 * Diferente do Historico (fila circular de tamanho fixo, que esquece as
 * jogadas antigas), aqui nada é descartado.
 *
 *   inicio -> [jogada 1] -> [jogada 2] -> [jogada 3] -> NULL
 *                                             ^ fim
 */
#ifndef REPLAY_H
#define REPLAY_H

#include "mercado.h"

typedef enum {
    JOGADA_OFERTA,     /* ofertou compra ou venda */
    JOGADA_ACEITE,     /* aceitou uma oferta */
    JOGADA_CANCELA,    /* cancelou uma oferta sua */
    JOGADA_PASSE       /* passou a vez */
} TipoJogada;

typedef struct {
    TipoJogada tipo;
    int jogador;          /* quem jogou */
    int rodada;           /* rodada em que jogou (1 a 8) */
    TipoOferta oferta;    /* oferta, aceite, cancela: tipo da oferta envolvida */
    int preco;            /* oferta, aceite, cancela: preço da oferta */
    int id_oferta;        /* aceite, cancela: qual oferta */
    int contraparte;      /* aceite: dono da oferta aceita */
} Jogada;

typedef struct replay Replay;   /* tipo opaco */

/* Cria uma fila vazia (com malloc). Saída: a fila, ou NULL sem memória. */
Replay *replay_cria(void);

/* Libera a fila e todos os nós. */
void replay_libera(Replay *r);

/* Enfileira uma jogada no fim. O(1). Saída: 1 se deu certo, 0 sem memória. */
int replay_adiciona(Replay *r, Jogada j);

/* Saída: quantas jogadas estão na fila. O(1). */
int replay_total(const Replay *r);

/* Copia em *saida a jogada de número i (0 = a primeira). O(i).
 * Saída: 1 se existe, 0 se i está fora da faixa. */
int replay_jogada(const Replay *r, int i, Jogada *saida);

/* Copia as jogadas, em ordem, para um vetor de até max posições. O(n).
 * Saída: quantas foram copiadas. Use para percorrer a fila toda. */
int replay_copia(const Replay *r, Jogada *vetor, int max);

/* Escreve em texto o que a jogada fez, por exemplo
 * "Ana ofertou VENDA a 46." ou "Jogador 2 (computador) comprou do Bruno por 44.".
 * nome_contraparte só é usado no aceite (dono da oferta aceita). */
void replay_descreve(const Jogada *j, const char *nome_jogador, const char *nome_contraparte,
                     int eh_computador, char *texto, int tam);

#endif
