/* bot.h - jogadores controlados pelo computador
 *
 * O bot joga com as MESMAS regras e a MESMA informação de um humano: ele só
 * usa as cartas que o jogador da vez pode ver (as reveladas e as 2 que ele
 * viu em segredo) e o que está à vista no mercado. Ele não "espia" as cartas
 * dos outros.
 *
 * Estratégia (igual nos três níveis), em ordem de prioridade:
 *   1. Aproveitar uma oferta boa: aceitar a venda mais barata (ou a compra
 *      mais cara) de outro jogador, se o preço estiver longe o bastante da
 *      soma que ele estima. Essa distância mínima é a "margem de segurança".
 *   2. Colocar ofertas: uma de COMPRA abaixo da estimativa e uma de VENDA
 *      acima dela, se ainda não tiver ofertas suas no mercado.
 *   3. Passar a vez.
 *
 * O que muda entre os níveis é QUÃO BEM ele estima a soma e QUÃO CUIDADOSO
 * ele é:
 *   - FÁCIL:   estima com um erro proposital de até 4 pontos, aceita
 *              negócios com pouca folga, não liga para quantos contratos já
 *              tem do mesmo lado e às vezes passa a vez sem motivo;
 *   - MÉDIO:   estima pelas cartas que conhece, com margem que diminui
 *              conforme conhece mais cartas e cresce a cada contrato que já
 *              tem do mesmo lado;
 *   - DIFÍCIL: como o médio, mas também "lê o mercado": quem oferta compra
 *              a um preço alto provavelmente viu cartas altas, e quem oferta
 *              venda barata provavelmente viu cartas baixas. Ele ajusta a
 *              estimativa com essas pistas e negocia com margem mais apertada.
 */
#ifndef BOT_H
#define BOT_H

#include "partida.h"

typedef enum {
    NIVEL_FACIL,
    NIVEL_MEDIO,
    NIVEL_DIFICIL,
    NUM_NIVEIS
} NivelBot;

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

/* Nome do nível para mostrar na tela ("fácil", "médio", "difícil"). */
const char *bot_nome_nivel(NivelBot nivel);

/* Margem de segurança do nível, dado quantas cartas o bot conhece. */
float bot_margem(NivelBot nivel, int cartas_conhecidas);

/* Soma que o bot do nível acredita que as cartas terão, do ponto de vista
 * do jogador da vez. Não altera a partida. */
float bot_estimativa(const Partida *p, NivelBot nivel);

/* Decide o que o jogador da vez faria, SEM alterar a partida. */
Decisao bot_decide(const Partida *p, NivelBot nivel);

/* Decide e executa a jogada do jogador da vez. Se a jogada escolhida for
 * recusada pelas regras, o bot passa a vez, para a partida sempre andar.
 * Escreve em descricao (até tam caracteres) o que aconteceu, para o histórico.
 * Saída: o resultado da ação executada. */
ResultadoAcao bot_joga(Partida *p, NivelBot nivel, char *descricao, int tam);

#endif
