/* jogador.c - implementação do TAD Jogador */
#include "jogador.h"

void jogador_inicia(Jogador *j, int id) {
    j->id = id;
    j->pontos = 0;
    j->num_contratos = 0;
    j->ofertas_abertas = 0;
    j->acoes = 0;
}

int jogador_pode_agir(const Jogador *j) {
    return j->acoes < MAX_ACOES;
}

int jogador_tem_espaco(const Jogador *j) {
    return j->num_contratos + j->ofertas_abertas < MAX_CONTRATOS_JOGADOR;
}

void jogador_registra_acao(Jogador *j) {
    j->acoes++;
}

void jogador_zera_acoes(Jogador *j) {
    j->acoes = 0;
}

int jogador_adiciona_contrato(Jogador *j, int id_contrato) {
    if (j->num_contratos >= MAX_CONTRATOS_JOGADOR) {
        return 0;
    }
    j->contratos[j->num_contratos] = id_contrato;
    j->num_contratos++;
    return 1;
}

void jogador_abre_oferta(Jogador *j) {
    j->ofertas_abertas++;
}

void jogador_fecha_oferta(Jogador *j) {
    if (j->ofertas_abertas > 0) {
        j->ofertas_abertas--;
    }
}

void jogador_zera_ofertas(Jogador *j) {
    j->ofertas_abertas = 0;
}
