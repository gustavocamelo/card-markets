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
        /* jogadores 0, 1, 2, 3 = fácil, médio, difícil, médio */
        NivelBot nivel = (NivelBot) (partida_vez(p) % NUM_NIVEIS);
        assert(bot_joga(p, nivel, desc, sizeof(desc)) == ACAO_OK);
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
    d = bot_decide(p, NIVEL_MEDIO);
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
        d = bot_decide(p, NIVEL_MEDIO);
        assert(d.tipo == BOT_OFERTAR && d.oferta == OFERTA_COMPRA);
        assert(d.preco < e.media);
        partida_libera(p);
    }

    /* 5. A margem diminui quando o bot conhece mais cartas (todos os níveis) */
    {
        int nv;
        for (nv = 0; nv < NUM_NIVEIS; nv++) {
            assert(bot_margem(nv, 2) > bot_margem(nv, 5) && bot_margem(nv, 5) > bot_margem(nv, 8));
        }
    }

    /* 6. Fácil: erra no máximo 4 pontos e mantém o mesmo erro na rodada */
    {
        Partida *p = partida_cria(3, 21);
        float media = mesa_estimativa(partida_mesa(p), 0).media;
        float f1 = bot_estimativa(p, NIVEL_FACIL), f2 = bot_estimativa(p, NIVEL_FACIL);
        assert(f1 == f2);
        assert(f1 - media <= 4.01f && media - f1 <= 4.01f);
        assert(bot_estimativa(p, NIVEL_MEDIO) == media);   /* médio não erra de propósito */
        partida_libera(p);
    }

    /* 7. Difícil lê o mercado: se outro jogador oferta COMPRA a um preço
     *    alto, ele conclui que esse jogador viu cartas altas e estima mais alto */
    {
        Partida *p = partida_cria(3, 22);
        assert(partida_ofertar(p, OFERTA_COMPRA, 60) == ACAO_OK);   /* jogador 0 */
        assert(partida_vez(p) == 1);
        assert(bot_estimativa(p, NIVEL_DIFICIL) > bot_estimativa(p, NIVEL_MEDIO) + 5);
        partida_libera(p);
    }
    {
        Partida *p = partida_cria(3, 23);
        assert(partida_ofertar(p, OFERTA_VENDA, 28) == ACAO_OK);    /* venda barata */
        assert(bot_estimativa(p, NIVEL_DIFICIL) < bot_estimativa(p, NIVEL_MEDIO) - 5);
        partida_libera(p);
    }

    /* 8. Muitas partidas só com bots, com 3 e 4 jogadores */
    for (s = 1; s <= 200; s++) {
        negocios += partida_de_bots(3 + (int) (s % 2), s);
    }
    assert(negocios > 0);   /* os bots realmente negociam entre si */

    /* 9. Os níveis se ordenam: em 900 partidas com um bot de cada nível
     *    (trocando de lugar), difícil faz mais pontos que médio, e médio
     *    mais que fácil. O programa "make campeonato" mostra os números. */
    {
        long pts[NUM_NIVEIS] = {0};
        char desc[128];
        int j;
        for (s = 1; s <= 900; s++) {
            Partida *p = partida_cria(3, 5000 + s);
            NivelBot niv[3];
            for (j = 0; j < 3; j++) niv[j] = (NivelBot) ((j + s) % 3);   /* gira os lugares */
            while (!partida_encerrada(p)) bot_joga(p, niv[partida_vez(p)], desc, sizeof(desc));
            for (j = 0; j < 3; j++) pts[niv[j]] += partida_jogador(p, j)->pontos;
            partida_libera(p);
        }
        assert(pts[NIVEL_DIFICIL] > pts[NIVEL_MEDIO]);
        assert(pts[NIVEL_MEDIO] > pts[NIVEL_FACIL]);
    }

    printf("teste_bot: OK (%d contratos em 200 partidas)\n", negocios);
    return 0;
}
