/* partida.h - interface do TAD Partida
 *
 * Coordena a partida inteira: de quem é a vez, as ações, o fim da rodada,
 * o fim do jogo e a liquidação dos contratos. É o único módulo que conhece
 * todos os outros.
 *
 * Regras de turno aplicadas aqui:
 *   - na sua vez, o jogador faz UMA ação (ofertar, aceitar, cancelar) ou passa;
 *     depois a vez vai para o próximo (índice circular);
 *   - passar não conta como ação; qualquer ação zera o contador de passes;
 *   - quem já fez 5 ações na rodada passa a vez automaticamente;
 *   - a rodada acaba quando todos passam em sequência: revela a próxima carta,
 *     cancela as ofertas abertas e zera as ações;
 *   - depois da 8ª carta revelada, os contratos são liquidados e o jogo acaba.
 *
 * Uma ação recusada (preço inválido, sem espaço etc.) não muda nada e não
 * passa a vez: o mesmo jogador pode tentar de novo.
 *
 * Partida é um TIPO OPACO: a struct está em partida.c.
 */
#ifndef PARTIDA_H
#define PARTIDA_H

#include "mesa.h"
#include "jogador.h"
#include "contrato.h"
#include "mercado.h"

#define MIN_JOGADORES 3
#define MAX_JOGADORES 4

typedef struct partida Partida;

typedef enum {
    ACAO_OK,
    ERRO_JOGO_ENCERRADO,
    ERRO_SEM_ACOES,            /* jogador já fez 5 ações na rodada */
    ERRO_PRECO_INVALIDO,       /* fora de PRECO_MIN..PRECO_MAX */
    ERRO_LIMITE_CONTRATOS,     /* já tem 5 entre contratos e ofertas */
    ERRO_OFERTA_INEXISTENTE,
    ERRO_PROPRIA_OFERTA,       /* tentou aceitar a própria oferta */
    ERRO_OFERTA_DE_OUTRO,      /* tentou cancelar oferta de outro jogador */
    ERRO_MEMORIA
} ResultadoAcao;

/* Cria e prepara uma partida: embaralha, monta a mesa e distribui as cartas
 * vistas. A semente controla o sorteio (a mesma semente gera a mesma partida,
 * útil nos testes).
 * Saída: a partida, ou NULL se o número de jogadores for inválido ou faltar
 * memória. */
Partida *partida_cria(int num_jogadores, unsigned int semente);

/* Libera a partida e tudo o que ela alocou. */
void partida_libera(Partida *p);

/* Ações do jogador da vez. Saída: ACAO_OK ou o motivo da recusa. */
ResultadoAcao partida_ofertar(Partida *p, TipoOferta tipo, int preco);
ResultadoAcao partida_aceitar(Partida *p, int id_oferta);
ResultadoAcao partida_cancelar(Partida *p, int id_oferta);
ResultadoAcao partida_passar(Partida *p);

/* Consultas (não alteram a partida) */
int partida_vez(const Partida *p);              /* ID do jogador da vez */
int partida_num_jogadores(const Partida *p);
int partida_rodada(const Partida *p);           /* de 1 a 8 */
int partida_encerrada(const Partida *p);        /* 1 depois da liquidação */
int partida_passes_seguidos(const Partida *p);
const Mesa *partida_mesa(const Partida *p);
const Mercado *partida_mercado(const Partida *p);
const Jogador *partida_jogador(const Partida *p, int id);
const ListaContratos *partida_contratos(const Partida *p);

/* Preenche ids com os jogadores de maior pontuação (mais de um em caso de
 * empate). Só faz sentido com a partida encerrada.
 * Saída: quantos vencedores. */
int partida_vencedores(const Partida *p, int ids[MAX_JOGADORES]);

/* Classificação final: preenche ordem com os IDs dos jogadores, do maior
 * para o menor número de pontos. Usa INSERTION SORT, que é estável: em caso
 * de empate, o jogador de ID menor continua na frente. O(n^2), com n <= 4.
 * Saída: quantos jogadores foram ordenados. */
int partida_classificacao(const Partida *p, int ordem[MAX_JOGADORES]);

/* Posição do jogador na classificação (1 = primeiro lugar). Jogadores
 * empatados ficam na mesma posição: 1 + quantos têm mais pontos que ele. */
int partida_posicao(const Partida *p, int id);

/* Texto curto para mostrar ao jogador quando uma ação é recusada. */
const char *partida_mensagem(ResultadoAcao r);

#endif
