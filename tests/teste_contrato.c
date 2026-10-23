/* teste_contrato.c - testes do TAD Contrato */
#include <assert.h>
#include <stdio.h>
#include "contrato.h"

int main(void) {
    ListaContratos lc;
    const Contrato *c;
    int i, id;

    contratos_inicia(&lc);
    assert(contratos_total(&lc) == 0);
    assert(contratos_get(&lc, 0) == NULL);

    /* 1. Criar: o ID é o índice */
    id = contratos_cria(&lc, 1, 2, 46);   /* jogador 1 compra do 2 por 46 */
    assert(id == 0);
    c = contratos_get(&lc, id);
    assert(c != NULL && c->comprador == 1 && c->vendedor == 2 && c->preco == 46);

    /* 2. Resultado (exemplo da explicação: soma final 50) */
    assert(contrato_resultado(c, 1, 50) == 4);    /* comprador ganha 4 */
    assert(contrato_resultado(c, 2, 50) == -4);   /* vendedor perde 4 */
    assert(contrato_resultado(c, 3, 50) == 0);    /* fora do contrato */

    /* 3. Exemplo da regra 7: vender por 30 um contrato que vale 44 dá -14 */
    id = contratos_cria(&lc, 0, 3, 30);
    assert(contrato_resultado(contratos_get(&lc, id), 3, 44) == -14);

    /* 4. Soma zero: comprador + vendedor = 0 para qualquer soma */
    for (i = 8; i <= 80; i++) {
        assert(contrato_resultado(c, 1, i) + contrato_resultado(c, 2, i) == 0);
    }

    /* 5. Vetor cheio: o 11º contrato é recusado */
    while (contratos_total(&lc) < MAX_CONTRATOS) {
        assert(contratos_cria(&lc, 0, 1, 40) >= 0);
    }
    assert(contratos_cria(&lc, 0, 1, 40) == -1);

    printf("teste_contrato: OK\n");
    return 0;
}
