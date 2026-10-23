/* contrato.c - implementação do TAD Contrato (vetor com ID = índice) */
#include <stddef.h>
#include "contrato.h"

void contratos_inicia(ListaContratos *lc) {
    lc->total = 0;
}

int contratos_cria(ListaContratos *lc, int comprador, int vendedor, int preco) {
    int id;
    if (lc->total >= MAX_CONTRATOS) {
        return -1;
    }
    id = lc->total;            /* o ID é a próxima posição livre */
    lc->itens[id].comprador = comprador;
    lc->itens[id].vendedor = vendedor;
    lc->itens[id].preco = preco;
    lc->total++;
    return id;
}

int contratos_total(const ListaContratos *lc) {
    return lc->total;
}

const Contrato *contratos_get(const ListaContratos *lc, int id) {
    if (id < 0 || id >= lc->total) {
        return NULL;
    }
    return &lc->itens[id];
}

int contrato_resultado(const Contrato *c, int jogador, int soma) {
    if (jogador == c->comprador) {
        return soma - c->preco;
    }
    if (jogador == c->vendedor) {
        return c->preco - soma;
    }
    return 0;
}
