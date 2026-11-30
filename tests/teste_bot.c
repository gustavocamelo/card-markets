/* teste_bot.c - testes dos jogadores controlados pelo computador */
#include <assert.h>
#include <stdio.h>
#include "bot.h"

#define LIMITE_JOGADAS 5000   /* uma partida real usa bem menos que isso */

/* Partida só com bots, do começo ao fim. Confere que termina e que as
 * regras continuam valendo. Saída: quantos contratos foram fechados. */
static int partida_de_bots(int num_jogadores, unsigned int semente) {
    Partida *p = partida_cria(num_jogadores, semente);
    char desc[128];
    int jogadas = 0, i, total = 0, contratos;

    while (!partida_encerrada(p)) {
        assert(bot_joga(p, desc, sizeof(desc)) == ACAO_OK);
        jogadas++;
        assert(jogadas < LIMITE_JOGADAS);          /* a partida sempre termina */
    }
    contratos = contratos_total(partida_contratos(p));
    for (i = 0; i < contratos; i++) {
        const Contrato *c = contratos_get(partida_contratos(p), i);
        assert(c->comprador != c->vendedor);       /* nunca negociou consigo mesmo */
        assert(c->preco >= PRECO_MIN && c->preco <= PRECO_MAX);
    }
    for (i = 0; i < num_jogadores; i++) {
        assert(partida_jogador(p, i)->num_contratos <= MAX_CONTRATOS_JOGADOR);
        total += partida_jogador(p, i)->pontos;
    }
    assert(total == 0);                            /* soma zero continua valendo */
    partida_libera(p);
    return contratos;
}

/* O jogador 0 (humano) faz uma oferta; depois é a vez do bot (jogador 1). */
static Decisao decisao_depois_de(TipoOferta tipo, int preco, int *id_oferta) {
    Partida *p = partida_cria(3, 11);
    Oferta v[1];
    Decisao d;
    assert(partida_ofertar(p, tipo, preco) == ACAO_OK);
    assert(partida_vez(p) == 1);
    mercado_lista(partida_mercado(p), tipo, v, 1);
    *id_oferta = v[0].id;
    d = bot_decide(p);
    partida_libera(p);
    return d;
}

int main(void) {
    unsigned int s;
    int id, negocios = 0;
    Decisao d;

    /* 1. Aproveita oferta muito boa: venda a 8 (barato) -> bot compra */
    d = decisao_depois_de(OFERTA_VENDA, PRECO_MIN, &id);
    assert(d.tipo == BOT_ACEITAR && d.id_oferta == id);

    /* 2. Compra a 80 (caro) -> bot vende */
    d = decisao_depois_de(OFERTA_COMPRA, PRECO_MAX, &id);
    assert(d.tipo == BOT_ACEITAR && d.id_oferta == id);

    /* 3. Não aceita oferta ruim para ele: comprar a 80 nunca vale a pena */
    d = decisao_depois_de(OFERTA_VENDA, PRECO_MAX, &id);
    assert(!(d.tipo == BOT_ACEITAR && d.id_oferta == id));

    /* 4. Mercado vazio: o bot oferta compra abaixo da sua estimativa */
    {
        Partida *p = partida_cria(4, 5);
        Estimativa e = mesa_estimativa(partida_mesa(p), 0);
        d = bot_decide(p);
        assert(d.tipo == BOT_OFERTAR && d.oferta == OFERTA_COMPRA);
        assert(d.preco < e.media);
        partida_libera(p);
    }

    /* 5. A margem diminui quando o bot conhece mais cartas */
    assert(bot_margem(2) > bot_margem(5) && bot_margem(5) > bot_margem(8));

    /* 6. Muitas partidas só com bots, com 3 e 4 jogadores */
    for (s = 1; s <= 200; s++) {
        negocios += partida_de_bots(3 + (int) (s % 2), s);
    }
    assert(negocios > 0);   /* os bots realmente negociam entre si */

    printf("teste_bot: OK (%d contratos em 200 partidas)\n", negocios);
    return 0;
}
