/* bot.h - jogadores controlados pelo computador
 *
 * O bot joga com as MESMAS regras e a MESMA informação de um humano: ele só
 * usa as cartas que o jogador da vez pode ver (as reveladas e as 2 que ele
 * viu em segredo), por meio de mesa_estimativa. Ele não "espia" as outras.
 *
 * Estratégia, em ordem de prioridade:
 *   1. Aproveitar uma oferta boa: aceitar a venda mais barata (ou a compra
 *      mais cara) de outro jogador, se o preço estiver longe o bastante da
 *      soma esperada. Essa distância mínima é a "margem de segurança".
 *   2. Colocar ofertas: uma de COMPRA abaixo da soma esperada e uma de VENDA
 *      acima dela, se ainda não tiver ofertas suas no mercado.
 *   3. Passar a vez.
 *
 * A margem diminui conforme o bot conhece mais cartas: com pouca informação
 * ele só negocia com bastante folga; no fim, aceita lucros menores.
 * E ela aumenta a cada contrato que ele já tem do mesmo lado (comprado ou
 * vendido), para ele não repetir a mesma aposta várias vezes.
 */
#ifndef BOT_H
#define BOT_H

#include "partida.h"

typedef enum {
    BOT_PASSAR,
    BOT_OFERTAR,
    BOT_ACEITAR
} TipoDecisao;

typedef struct {
    TipoDecisao tipo;
    TipoOferta oferta;   /* BOT_OFERTAR: compra ou venda */
    int preco;           /* BOT_OFERTAR: preço da oferta */
    int id_oferta;       /* BOT_ACEITAR: qual oferta do mercado aceitar */
} Decisao;

/* Margem de segurança usada pelo bot, dado quantas cartas ele conhece. */
float bot_margem(int cartas_conhecidas);

/* Decide o que o jogador da vez faria, SEM alterar a partida. */
Decisao bot_decide(const Partida *p);

/* Decide e executa a jogada do jogador da vez. Se a jogada escolhida for
 * recusada pelas regras, o bot passa a vez, para a partida sempre andar.
 * Escreve em descricao (até tam caracteres) o que aconteceu, para o histórico.
 * Saída: o resultado da ação executada. */
ResultadoAcao bot_joga(Partida *p, char *descricao, int tam);

#endif
