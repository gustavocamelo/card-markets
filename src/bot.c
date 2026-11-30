/* bot.c - implementação dos jogadores controlados pelo computador */
#include <stdio.h>
#include "bot.h"

#define MAX_OFERTAS_BOT 40   /* cabe o mercado inteiro: 4 jogadores x 5 ofertas x 2 */
#define FOLGA_POR_CONTRATO 2.0f  /* folga extra por contrato que ele já tem do mesmo lado */

float bot_margem(int cartas_conhecidas) {
    /* meio ponto de folga fixo + 0,35 por carta que ele não conhece */
    return 0.5f + 0.35f * (MESA_TAM - cartas_conhecidas);
}

/* Preço inteiro (arredondado) dentro da faixa permitida. */
static int limita_preco(float x) {
    int v = (int) (x + 0.5f);   /* x é sempre positivo aqui */
    if (v < PRECO_MIN) v = PRECO_MIN;
    if (v > PRECO_MAX) v = PRECO_MAX;
    return v;
}

/* Procura, numa lista do mercado (já ordenada da melhor para a pior), a
 * primeira oferta que não é do próprio jogador. Também informa se ele já
 * tem alguma oferta naquela lista. Saída: 1 se achou oferta de outro. */
/* Conta quantos contratos o jogador tem como comprador e como vendedor. */
static void conta_posicao(const Partida *p, const Jogador *j, int *compras, int *vendas) {
    int i;
    *compras = *vendas = 0;
    for (i = 0; i < j->num_contratos; i++) {
        const Contrato *c = contratos_get(partida_contratos(p), j->contratos[i]);
        if (c->comprador == j->id) (*compras)++;
        else (*vendas)++;
    }
}

static int melhor_de_outro(const Mercado *m, TipoOferta tipo, int eu,
                           Oferta *saida, int *tenho_oferta) {
    Oferta v[MAX_OFERTAS_BOT];
    int n = mercado_lista(m, tipo, v, MAX_OFERTAS_BOT);
    int i, achou = 0;

    *tenho_oferta = 0;
    for (i = 0; i < n; i++) {
        if (v[i].jogador == eu) {
            *tenho_oferta = 1;
        } else if (!achou) {
            *saida = v[i];
            achou = 1;
        }
    }
    return achou;
}

Decisao bot_decide(const Partida *p) {
    Decisao d = {BOT_PASSAR, OFERTA_COMPRA, 0, -1};
    int eu = partida_vez(p);
    const Jogador *j = partida_jogador(p, eu);
    const Mercado *m = partida_mercado(p);
    Estimativa e = mesa_estimativa(partida_mesa(p), eu);
    float margem = bot_margem(e.conhecidas);
    float margem_compra, margem_venda;
    Oferta venda = {0, 0, OFERTA_VENDA, 0}, compra = {0, 0, OFERTA_COMPRA, 0};
    int tem_venda, tem_compra, minha_venda, minha_compra, compras, vendas;
    float lucro_venda = -1000, lucro_compra = -1000;

    if (partida_encerrada(p) || !jogador_pode_agir(j) || !jogador_tem_espaco(j)) {
        return d;   /* sem ações ou sem espaço para contratos: passa */
    }

    /* Quanto mais contratos ele já tem de um lado, mais folga exige para
     * fazer outro igual: assim não aposta tudo na mesma direção. */
    conta_posicao(p, j, &compras, &vendas);
    margem_compra = margem + FOLGA_POR_CONTRATO * compras;
    margem_venda = margem + FOLGA_POR_CONTRATO * vendas;

    tem_venda = melhor_de_outro(m, OFERTA_VENDA, eu, &venda, &minha_venda);
    tem_compra = melhor_de_outro(m, OFERTA_COMPRA, eu, &compra, &minha_compra);

    /* 1. Oportunidades. Aceitar uma VENDA = comprar: lucro esperado é
     *    (soma esperada - preço). Aceitar uma COMPRA = vender: (preço - soma). */
    if (tem_venda) lucro_venda = e.media - venda.preco;
    if (tem_compra) lucro_compra = compra.preco - e.media;

    if (lucro_venda >= margem_compra && lucro_venda >= lucro_compra) {
        d.tipo = BOT_ACEITAR;
        d.id_oferta = venda.id;
        return d;
    }
    if (lucro_compra >= margem_venda) {
        d.tipo = BOT_ACEITAR;
        d.id_oferta = compra.id;
        return d;
    }

    /* 2. Ofertas próprias, uma de cada lado, afastadas da soma esperada */
    if (!minha_compra) {
        d.tipo = BOT_OFERTAR;
        d.oferta = OFERTA_COMPRA;
        d.preco = limita_preco(e.media - margem_compra);
        return d;
    }
    if (!minha_venda) {
        d.tipo = BOT_OFERTAR;
        d.oferta = OFERTA_VENDA;
        d.preco = limita_preco(e.media + margem_venda);
        return d;
    }

    /* 3. Nada a fazer */
    return d;
}

ResultadoAcao bot_joga(Partida *p, char *descricao, int tam) {
    int eu = partida_vez(p);
    Decisao d = bot_decide(p);
    ResultadoAcao r = ACAO_OK;
    Oferta o;

    if (d.tipo == BOT_OFERTAR) {
        r = partida_ofertar(p, d.oferta, d.preco);
        if (r == ACAO_OK) {
            snprintf(descricao, tam, "Jogador %d (computador) ofertou %s a %d.", eu + 1,
                     d.oferta == OFERTA_COMPRA ? "COMPRA" : "VENDA", d.preco);
            return r;
        }
    } else if (d.tipo == BOT_ACEITAR && mercado_busca(partida_mercado(p), d.id_oferta, &o)) {
        r = partida_aceitar(p, d.id_oferta);
        if (r == ACAO_OK) {
            snprintf(descricao, tam, "Jogador %d (computador) %s Jogador %d por %d.", eu + 1,
                     o.tipo == OFERTA_VENDA ? "comprou do" : "vendeu para o",
                     o.jogador + 1, o.preco);
            return r;
        }
    }

    /* decidiu passar, ou a jogada foi recusada: passa a vez */
    snprintf(descricao, tam, "Jogador %d (computador) passou.", eu + 1);
    return partida_passar(p);
}
