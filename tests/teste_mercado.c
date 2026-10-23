/* teste_mercado.c - testes do TAD Mercado */
#include <assert.h>
#include <stdio.h>
#include "mercado.h"

int main(void) {
    Mercado *m = mercado_cria();
    Oferta v[10], o;
    int id42, id46, id50, idc1, idc2, idc3, n;

    assert(m != NULL);
    assert(mercado_quantidade(m, OFERTA_VENDA) == 0);

    /* 1. Vendas entram fora de ordem e saem do menor para o maior */
    id50 = mercado_adiciona(m, 0, OFERTA_VENDA, 50);
    id42 = mercado_adiciona(m, 1, OFERTA_VENDA, 42);
    id46 = mercado_adiciona(m, 2, OFERTA_VENDA, 46);
    n = mercado_lista(m, OFERTA_VENDA, v, 10);
    assert(n == 3);
    assert(v[0].preco == 42 && v[1].preco == 46 && v[2].preco == 50);

    /* 2. Compras saem do maior para o menor; empate mantém ordem de chegada */
    idc1 = mercado_adiciona(m, 0, OFERTA_COMPRA, 40);
    idc2 = mercado_adiciona(m, 1, OFERTA_COMPRA, 44);
    idc3 = mercado_adiciona(m, 2, OFERTA_COMPRA, 40);
    n = mercado_lista(m, OFERTA_COMPRA, v, 10);
    assert(n == 3);
    assert(v[0].id == idc2 && v[1].id == idc1 && v[2].id == idc3);

    /* 3. IDs são únicos e a busca acha nas duas listas */
    assert(id42 != id46 && id46 != id50);
    assert(mercado_busca(m, id46, &o) == 1 && o.preco == 46 && o.jogador == 2);
    assert(mercado_busca(m, idc2, &o) == 1 && o.tipo == OFERTA_COMPRA);
    assert(mercado_busca(m, 999, &o) == 0);

    /* 4. Remover do meio mantém a lista ligada */
    assert(mercado_remove(m, id46, &o) == 1 && o.preco == 46);
    n = mercado_lista(m, OFERTA_VENDA, v, 10);
    assert(n == 2 && v[0].preco == 42 && v[1].preco == 50);
    assert(mercado_busca(m, id46, NULL) == 0);

    /* 5. Remover o primeiro e o último */
    assert(mercado_remove(m, id42, NULL) == 1);
    assert(mercado_remove(m, id50, NULL) == 1);
    assert(mercado_quantidade(m, OFERTA_VENDA) == 0);
    assert(mercado_remove(m, id50, NULL) == 0);   /* já não existe */

    /* 6. mercado_lista respeita o máximo pedido */
    assert(mercado_lista(m, OFERTA_COMPRA, v, 2) == 2);

    /* 7. Limpar esvazia tudo */
    mercado_limpa(m);
    assert(mercado_quantidade(m, OFERTA_COMPRA) == 0);
    assert(mercado_quantidade(m, OFERTA_VENDA) == 0);

    /* 8. Depois de limpar, continua funcionando */
    assert(mercado_adiciona(m, 3, OFERTA_VENDA, 60) > 0);
    mercado_libera(m);   /* libera também a oferta que sobrou */

    printf("teste_mercado: OK\n");
    return 0;
}
