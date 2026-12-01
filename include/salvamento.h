/* salvamento.h - salvar e continuar uma partida
 *
 * O arquivo guarda só o essencial, em texto simples:
 *   - a sessão (lugares, placar acumulado);
 *   - a semente do embaralhamento da partida atual;
 *   - a lista de jogadas (o TAD Replay).
 * Para continuar, a partida é recriada com a mesma semente e as jogadas são
 * reaplicadas uma a uma (partida_reconstroi). Assim o arquivo é pequeno e
 * não dá para "editar" as cartas: cada jogada passa de novo pelas regras.
 *
 * Exemplo de arquivo:
 *   CARDMARKETS 2
 *   jogadores 3
 *   lugares -1 2 0
 *   sessao 1
 *   pontos 4 -4 0
 *   vitorias 1 0 0
 *   nome Ana
 *   nome Jogador 2
 *   nome Jogador 3
 *   semente 1764581234
 *   jogadas 3
 *   O 0 1 46        <- oferta: jogador 0, venda (1), preço 46
 *   A 1 1           <- aceite: jogador 1, oferta de ID 1
 *   P 2             <- passe: jogador 2
 *   (C = cancela: jogador, ID da oferta)
 */
#ifndef SALVAMENTO_H
#define SALVAMENTO_H

#include "sessao.h"
#include "historico.h"

#define ARQUIVO_SALVO "cardmarkets_salvo.txt"

/* Grava a sessão e a partida no arquivo (substitui o que havia).
 * Saída: 1 se gravou, 0 se não foi possível abrir ou escrever o arquivo. */
int salvamento_grava(const char *arquivo, const Sessao *s, const Partida *p);

/* Lê o arquivo, preenche *s e recria a partida.
 * Saída: a partida, ou NULL se o arquivo não existe ou está corrompido. */
Partida *salvamento_carrega(const char *arquivo, Sessao *s);

/* Refaz o histórico das últimas jogadas a partir do replay da partida
 * (usado ao continuar uma partida salva). Inclui as linhas de fim de rodada. */
void salvamento_refaz_historico(const Partida *p, const Sessao *s, Historico *h);

/* Texto da linha de fim de rodada, igual nas duas interfaces. */
void salvamento_texto_fim_rodada(const Partida *p, int rodada, char *texto, int tam);

/* Saída: 1 se o arquivo existe. */
int salvamento_existe(const char *arquivo);

/* Apaga o arquivo. Saída: 1 se apagou. */
int salvamento_apaga(const char *arquivo);

#endif
