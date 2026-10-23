/* teste_jogador.c - testes do TAD Jogador */
#include <assert.h>
#include <stdio.h>
#include "jogador.h"

int main(void) {
    Jogador j;
    int i;

    jogador_inicia(&j, 2);
    assert(j.id == 2 && j.pontos == 0);

    /* 1. Limite de 5 ações por rodada */
    for (i = 0; i < MAX_ACOES; i++) {
        assert(jogador_pode_agir(&j) == 1);
        jogador_registra_acao(&j);
    }
    assert(jogador_pode_agir(&j) == 0);
    jogador_zera_acoes(&j);
    assert(jogador_pode_agir(&j) == 1);

    /* 2. Limite de 5 entre contratos e ofertas abertas */
    jogador_abre_oferta(&j);
    jogador_abre_oferta(&j);
    assert(jogador_adiciona_contrato(&j, 0) == 1);
    assert(jogador_adiciona_contrato(&j, 1) == 1);
    assert(jogador_tem_espaco(&j) == 1);       /* 2 ofertas + 2 contratos = 4 */
    assert(jogador_adiciona_contrato(&j, 2) == 1);
    assert(jogador_tem_espaco(&j) == 0);       /* 2 + 3 = 5 */

    /* 3. Fechar uma oferta libera espaço */
    jogador_fecha_oferta(&j);
    assert(jogador_tem_espaco(&j) == 1);
    jogador_zera_ofertas(&j);
    assert(j.ofertas_abertas == 0);
    jogador_fecha_oferta(&j);                  /* nunca fica negativo */
    assert(j.ofertas_abertas == 0);

    /* 4. No máximo 5 contratos guardados */
    assert(jogador_adiciona_contrato(&j, 3) == 1);
    assert(jogador_adiciona_contrato(&j, 4) == 1);
    assert(jogador_adiciona_contrato(&j, 5) == 0);
    assert(j.num_contratos == 5 && j.contratos[4] == 4);

    printf("teste_jogador: OK\n");
    return 0;
}
