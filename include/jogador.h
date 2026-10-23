/* jogador.h - interface do TAD Jogador
 *
 * Guarda o estado de cada participante e confere os limites das regras:
 *   - no máximo 5 ações por rodada;
 *   - no máximo 5 contratos ao mesmo tempo, contando contratos fechados
 *     e ofertas abertas.
 *
 * O jogador guarda só os IDs dos seus contratos (os dados ficam no vetor de
 * contratos), para não duplicar informação entre comprador e vendedor.
 */
#ifndef JOGADOR_H
#define JOGADOR_H

#define MAX_ACOES               5
#define MAX_CONTRATOS_JOGADOR   5

typedef struct {
    int id;                                  /* 0 a 3 */
    int pontos;                              /* calculados na liquidação */
    int contratos[MAX_CONTRATOS_JOGADOR];    /* IDs dos contratos fechados */
    int num_contratos;
    int ofertas_abertas;                     /* ofertas dele no mercado */
    int acoes;                               /* ações feitas na rodada */
} Jogador;

/* Prepara um jogador novo, com tudo zerado. */
void jogador_inicia(Jogador *j, int id);

/* Saída: 1 se o jogador ainda pode fazer ações nesta rodada (menos de 5). */
int jogador_pode_agir(const Jogador *j);

/* Saída: 1 se o jogador ainda pode ter mais um contrato ou oferta
 * (contratos + ofertas abertas < 5). */
int jogador_tem_espaco(const Jogador *j);

/* Conta mais uma ação na rodada. */
void jogador_registra_acao(Jogador *j);

/* Zera o contador de ações (início de rodada). */
void jogador_zera_acoes(Jogador *j);

/* Guarda o ID de um contrato novo do jogador.
 * Saída: 1 se deu certo, 0 se ele já tinha 5 contratos. */
int jogador_adiciona_contrato(Jogador *j, int id_contrato);

/* Atualizam a contagem de ofertas abertas do jogador no mercado. */
void jogador_abre_oferta(Jogador *j);
void jogador_fecha_oferta(Jogador *j);
void jogador_zera_ofertas(Jogador *j);

#endif
