/* bot.c - implementação dos jogadores controlados pelo computador */
#include <stdio.h>
#include "bot.h"

#define MAX_OFERTAS_BOT 40   /* cabe o mercado inteiro: 4 jogadores x 5 ofertas x 2 */

/* Os "botões de ajuste" de cada nível. Mudar um nível é mudar esta tabela. */
typedef struct {
    float margem_fixa;        /* folga mínima para negociar */
    float margem_por_carta;   /* folga extra por carta desconhecida */
    float folga_por_contrato; /* folga extra por contrato já feito do mesmo lado */
    int erro_maximo;          /* erro proposital na estimativa (0 = nenhum) */
    int le_mercado;           /* 1 = usa as ofertas dos outros como pista */
    int passa_a_toa;          /* 1 = às vezes passa a vez sem motivo */
} Parametros;

static const Parametros PARAMETROS[NUM_NIVEIS] = {
    /* FÁCIL   */ {0.3f, 0.20f, 0.0f, 4, 0, 1},
    /* MÉDIO   */ {0.5f, 0.35f, 2.0f, 0, 0, 0},
    /* DIFÍCIL */ {0.4f, 0.25f, 1.5f, 0, 1, 0},
};

#define PESO_PISTAS     0.6f  /* quanto o difícil confia nas pistas do mercado */
#define MARGEM_SUPOSTA  2.0f  /* quanto ele supõe que os outros ofertam longe da estimativa */

const char *bot_nome_nivel(NivelBot nivel) {
    switch (nivel) {
        case NIVEL_FACIL:   return "fácil";
        case NIVEL_MEDIO:   return "médio";
        case NIVEL_DIFICIL: return "difícil";
        default:            return "?";
    }
}

float bot_margem(NivelBot nivel, int cartas_conhecidas) {
    const Parametros *k = &PARAMETROS[nivel];
    return k->margem_fixa + k->margem_por_carta * (MESA_TAM - cartas_conhecidas);
}

/* Preço inteiro (arredondado) dentro da faixa permitida. */
static int limita_preco(float x) {
    int v = (int) (x + 0.5f);   /* x é sempre positivo aqui */
    if (v < PRECO_MIN) v = PRECO_MIN;
    if (v > PRECO_MAX) v = PRECO_MAX;
    return v;
}

/* Número "aleatório" que depende só do jogador, da rodada e das cartas.
 * Assim o erro do bot fácil fica igual durante a rodada inteira (ele não
 * muda de opinião a cada jogada) e os testes dão sempre o mesmo resultado. */
static unsigned int sorteio_fixo(const Partida *p, int eu) {
    const Mesa *m = partida_mesa(p);
    unsigned int h = 2166136261u;
    int i;
    h = (h ^ (unsigned int) (eu + 1)) * 16777619u;
    h = (h ^ (unsigned int) partida_rodada(p)) * 16777619u;
    for (i = 0; i < MESA_TAM; i++) {
        h = (h ^ (unsigned int) m->pos[i].valor) * 16777619u;
    }
    return h;
}

/* Pistas do mercado: para cada outro jogador com ofertas abertas, estima o
 * que ele acha da soma e compara com o que só as cartas reveladas indicam.
 * Se ele oferta compra a 50 quando a estimativa pública é 44, deve ter visto
 * cartas altas: a pista é positiva. Saída: a soma das pistas. */
static float pistas_do_mercado(const Partida *p, int eu) {
    const Mercado *m = partida_mercado(p);
    float publica = mesa_estimativa(partida_mesa(p), VISAO_PUBLICA).media;
    Oferta v[MAX_OFERTAS_BOT];
    float maior_compra[MAX_JOGADORES] = {0}, menor_venda[MAX_JOGADORES] = {0}, soma = 0;
    int tem_compra[MAX_JOGADORES] = {0}, tem_venda[MAX_JOGADORES] = {0};
    int i, n, j;

    /* melhor compra e melhor venda de cada jogador */
    n = mercado_lista(m, OFERTA_COMPRA, v, MAX_OFERTAS_BOT);
    for (i = 0; i < n; i++) {
        j = v[i].jogador;
        if (!tem_compra[j] || v[i].preco > maior_compra[j]) maior_compra[j] = (float) v[i].preco;
        tem_compra[j] = 1;
    }
    n = mercado_lista(m, OFERTA_VENDA, v, MAX_OFERTAS_BOT);
    for (i = 0; i < n; i++) {
        j = v[i].jogador;
        if (!tem_venda[j] || v[i].preco < menor_venda[j]) menor_venda[j] = (float) v[i].preco;
        tem_venda[j] = 1;
    }

    /* o que cada um parece achar da soma, comparado com a estimativa pública */
    for (j = 0; j < partida_num_jogadores(p); j++) {
        float acha;
        if (j == eu || (!tem_compra[j] && !tem_venda[j])) continue;
        if (tem_compra[j] && tem_venda[j]) {
            acha = (maior_compra[j] + menor_venda[j]) / 2;   /* no meio das duas */
        } else if (tem_compra[j]) {
            acha = maior_compra[j] + MARGEM_SUPOSTA;          /* compra abaixo do que acha */
        } else {
            acha = menor_venda[j] - MARGEM_SUPOSTA;           /* vende acima do que acha */
        }
        soma += acha - publica;
    }
    return soma;
}

float bot_estimativa(const Partida *p, NivelBot nivel) {
    int eu = partida_vez(p);
    const Parametros *k = &PARAMETROS[nivel];
    float e = mesa_estimativa(partida_mesa(p), eu).media;

    if (k->erro_maximo > 0) {
        /* erro proposital entre -erro_maximo e +erro_maximo */
        int faixa = 2 * k->erro_maximo + 1;
        e += (float) ((int) (sorteio_fixo(p, eu) % (unsigned int) faixa) - k->erro_maximo);
    }
    if (k->le_mercado) {
        e += PESO_PISTAS * pistas_do_mercado(p, eu);
    }
    return e;
}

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

/* Procura, numa lista do mercado (já ordenada da melhor para a pior), a
 * primeira oferta que não é do próprio jogador. Também informa se ele já
 * tem alguma oferta naquela lista. Saída: 1 se achou oferta de outro. */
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

Decisao bot_decide(const Partida *p, NivelBot nivel) {
    Decisao d = {BOT_PASSAR, OFERTA_COMPRA, 0, -1};
    const Parametros *k = &PARAMETROS[nivel];
    int eu = partida_vez(p);
    const Jogador *j = partida_jogador(p, eu);
    const Mercado *m = partida_mercado(p);
    int conhecidas = mesa_estimativa(partida_mesa(p), eu).conhecidas;
    float e = bot_estimativa(p, nivel);
    float margem = bot_margem(nivel, conhecidas);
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
    margem_compra = margem + k->folga_por_contrato * compras;
    margem_venda = margem + k->folga_por_contrato * vendas;

    tem_venda = melhor_de_outro(m, OFERTA_VENDA, eu, &venda, &minha_venda);
    tem_compra = melhor_de_outro(m, OFERTA_COMPRA, eu, &compra, &minha_compra);

    /* 1. Oportunidades. Aceitar uma VENDA = comprar: lucro esperado é
     *    (soma estimada - preço). Aceitar uma COMPRA = vender: (preço - soma). */
    if (tem_venda) lucro_venda = e - venda.preco;
    if (tem_compra) lucro_compra = compra.preco - e;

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

    /* O fácil se distrai: em 1 de cada 4 rodadas, não coloca ofertas */
    if (k->passa_a_toa && (sorteio_fixo(p, eu) >> 8) % 4 == 0) {
        return d;
    }

    /* 2. Ofertas próprias, uma de cada lado, afastadas da estimativa */
    if (!minha_compra) {
        d.tipo = BOT_OFERTAR;
        d.oferta = OFERTA_COMPRA;
        d.preco = limita_preco(e - margem_compra);
        return d;
    }
    if (!minha_venda) {
        d.tipo = BOT_OFERTAR;
        d.oferta = OFERTA_VENDA;
        d.preco = limita_preco(e + margem_venda);
        return d;
    }

    /* 3. Nada a fazer */
    return d;
}

ResultadoAcao bot_joga(Partida *p, NivelBot nivel, char *descricao, int tam) {
    int eu = partida_vez(p);
    Decisao d = bot_decide(p, nivel);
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
