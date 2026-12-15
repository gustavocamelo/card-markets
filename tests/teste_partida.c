/* teste_partida.c - testes do TAD Partida (regras e fluxo do jogo) */
#include <assert.h>
#include <stdio.h>
#include "partida.h"

/* Todos passam até a rodada acabar. */
static void todos_passam(Partida *p) {
    int rodada = partida_rodada(p);
    while (partida_rodada(p) == rodada && !partida_encerrada(p)) {
        assert(partida_passar(p) == ACAO_OK);
    }
}

/* Primeira oferta de um tipo no mercado (a melhor). */
static Oferta melhor_oferta(const Partida *p, TipoOferta tipo) {
    Oferta v[1];
    assert(mercado_lista(partida_mercado(p), tipo, v, 1) == 1);
    return v[0];
}

static void testa_criacao(void) {
    Partida *p;
    assert(partida_cria(2, 1) == NULL);   /* poucos jogadores */
    assert(partida_cria(5, 1) == NULL);   /* jogadores demais */

    p = partida_cria(4, 1);
    assert(p != NULL);
    assert(partida_num_jogadores(p) == 4);
    assert(partida_vez(p) == 0);
    assert(partida_rodada(p) == 1);
    assert(partida_encerrada(p) == 0);
    assert(mesa_num_reveladas(partida_mesa(p)) == 0);
    partida_libera(p);
}

/* Fluxo da Fase 2: oferta -> aceite -> contrato */
static void testa_fluxo_oferta_aceite(void) {
    Partida *p = partida_cria(3, 2);
    Oferta o;
    const Contrato *c;

    /* Jogador 0 oferta venda a 46: vai para o mercado e a vez passa */
    assert(partida_ofertar(p, OFERTA_VENDA, 46) == ACAO_OK);
    assert(mercado_quantidade(partida_mercado(p), OFERTA_VENDA) == 1);
    assert(partida_jogador(p, 0)->ofertas_abertas == 1);
    assert(partida_vez(p) == 1);

    /* Jogador 1 aceita: compra do jogador 0 por 46 */
    o = melhor_oferta(p, OFERTA_VENDA);
    assert(partida_aceitar(p, o.id) == ACAO_OK);
    assert(mercado_quantidade(partida_mercado(p), OFERTA_VENDA) == 0);
    assert(contratos_total(partida_contratos(p)) == 1);
    c = contratos_get(partida_contratos(p), 0);
    assert(c->comprador == 1 && c->vendedor == 0 && c->preco == 46);
    assert(partida_jogador(p, 0)->ofertas_abertas == 0);
    assert(partida_jogador(p, 0)->num_contratos == 1);
    assert(partida_jogador(p, 1)->num_contratos == 1);
    assert(partida_vez(p) == 2);

    /* Jogador 2 oferta compra a 40; jogador 0 aceita: vende para o 2 */
    assert(partida_ofertar(p, OFERTA_COMPRA, 40) == ACAO_OK);
    o = melhor_oferta(p, OFERTA_COMPRA);
    assert(partida_aceitar(p, o.id) == ACAO_OK);
    c = contratos_get(partida_contratos(p), 1);
    assert(c->comprador == 2 && c->vendedor == 0 && c->preco == 40);
    partida_libera(p);
}

static void testa_recusas(void) {
    Partida *p = partida_cria(3, 3);
    Oferta o;

    /* Preço fora da faixa: recusado, nada muda, a vez não passa */
    assert(partida_ofertar(p, OFERTA_VENDA, 7) == ERRO_PRECO_INVALIDO);
    assert(partida_ofertar(p, OFERTA_VENDA, 81) == ERRO_PRECO_INVALIDO);
    assert(partida_vez(p) == 0);
    assert(partida_jogador(p, 0)->acoes == 0);

    /* Aceitar oferta que não existe */
    assert(partida_aceitar(p, 999) == ERRO_OFERTA_INEXISTENTE);

    /* Jogador 0 oferta; jogadores 1 e 2 passam; jogador 0 tenta aceitar a própria */
    assert(partida_ofertar(p, OFERTA_VENDA, 50) == ACAO_OK);
    o = melhor_oferta(p, OFERTA_VENDA);
    assert(partida_passar(p) == ACAO_OK);   /* jogador 1 */
    /* Jogador 2 tenta cancelar a oferta do jogador 0 */
    assert(partida_cancelar(p, o.id) == ERRO_OFERTA_DE_OUTRO);
    assert(partida_passar(p) == ACAO_OK);   /* jogador 2 */
    assert(partida_vez(p) == 0);
    assert(partida_aceitar(p, o.id) == ERRO_PROPRIA_OFERTA);

    /* Cancelar a própria oferta funciona e libera o espaço */
    assert(partida_cancelar(p, o.id) == ACAO_OK);
    assert(mercado_quantidade(partida_mercado(p), OFERTA_VENDA) == 0);
    assert(partida_jogador(p, 0)->ofertas_abertas == 0);
    partida_libera(p);
}

static void testa_limite_contratos(void) {
    Partida *p = partida_cria(3, 4);
    Oferta o;
    int i;

    /* Rodada 1: 4 vezes o jogador 0 vende e o jogador 1 compra.
     * Os contratos fechados continuam valendo nas rodadas seguintes. */
    for (i = 0; i < 4; i++) {
        assert(partida_vez(p) == 0);
        assert(partida_ofertar(p, OFERTA_VENDA, 40 + i) == ACAO_OK);
        o = melhor_oferta(p, OFERTA_VENDA);
        assert(partida_aceitar(p, o.id) == ACAO_OK);   /* jogador 1 */
        assert(partida_passar(p) == ACAO_OK);          /* jogador 2 */
    }
    assert(partida_jogador(p, 0)->num_contratos == 4);
    todos_passam(p);
    assert(partida_rodada(p) == 2);

    /* Rodada 2: jogador 0 abre 1 oferta e chega a 4 contratos + 1 oferta = 5 */
    while (partida_vez(p) != 0) {
        partida_passar(p);
    }
    assert(partida_ofertar(p, OFERTA_VENDA, 50) == ACAO_OK);
    assert(partida_passar(p) == ACAO_OK);                          /* jogador 1 */
    assert(partida_ofertar(p, OFERTA_COMPRA, 30) == ACAO_OK);      /* jogador 2 */
    assert(partida_vez(p) == 0);

    /* Sem espaço: nem ofertar de novo, nem aceitar a oferta do jogador 2 */
    assert(partida_ofertar(p, OFERTA_VENDA, 60) == ERRO_LIMITE_CONTRATOS);
    o = melhor_oferta(p, OFERTA_COMPRA);
    assert(partida_aceitar(p, o.id) == ERRO_LIMITE_CONTRATOS);

    /* Cancelar a oferta aberta libera espaço de novo */
    o = melhor_oferta(p, OFERTA_VENDA);
    assert(partida_cancelar(p, o.id) == ACAO_OK);
    assert(jogador_tem_espaco(partida_jogador(p, 0)));
    partida_libera(p);
}

static void testa_limite_acoes(void) {
    Partida *p = partida_cria(3, 5);
    int i;

    /* Jogador 0 faz 4 ofertas e cancela 1 (5 ações); os outros só passam */
    for (i = 0; i < 4; i++) {
        assert(partida_ofertar(p, OFERTA_COMPRA, 30 + i) == ACAO_OK);
        partida_passar(p);
        partida_passar(p);
    }
    assert(partida_cancelar(p, melhor_oferta(p, OFERTA_COMPRA).id) == ACAO_OK);
    assert(partida_jogador(p, 0)->acoes == MAX_ACOES);

    /* Jogador 1 passa, jogador 2 passa: o jogador 0 passa automaticamente
     * (já fez 5 ações), completando os 3 passes e encerrando a rodada. */
    assert(partida_rodada(p) == 1);
    partida_passar(p);
    partida_passar(p);
    assert(partida_rodada(p) == 2);
    assert(partida_jogador(p, 0)->acoes == 0);   /* zerou na rodada nova */
    partida_libera(p);
}

static void testa_fim_de_rodada(void) {
    Partida *p = partida_cria(4, 6);

    assert(partida_ofertar(p, OFERTA_VENDA, 44) == ACAO_OK);   /* jogador 0 */
    /* 3 passes não bastam (são 4 jogadores) */
    partida_passar(p);
    partida_passar(p);
    partida_passar(p);
    assert(partida_rodada(p) == 1);
    /* O 4º passe seguido encerra a rodada */
    partida_passar(p);
    assert(partida_rodada(p) == 2);
    assert(mesa_num_reveladas(partida_mesa(p)) == 1);
    assert(mercado_quantidade(partida_mercado(p), OFERTA_VENDA) == 0);
    assert(partida_jogador(p, 0)->ofertas_abertas == 0);
    assert(partida_passes_seguidos(p) == 0);
    partida_libera(p);
}

/* Partida inteira: 8 rodadas, liquidação e soma zero */
static void testa_partida_completa(void) {
    Partida *p = partida_cria(4, 7);
    int soma, j, total = 0, ids[MAX_JOGADORES], n;
    Oferta o;

    /* Rodada 1: jogador 0 vende a 46 para o 1; jogador 2 compra a 40 do 3 */
    partida_ofertar(p, OFERTA_VENDA, 46);              /* J0 */
    o = melhor_oferta(p, OFERTA_VENDA);
    assert(partida_aceitar(p, o.id) == ACAO_OK);       /* J1 compra */
    partida_ofertar(p, OFERTA_COMPRA, 40);             /* J2 */
    o = melhor_oferta(p, OFERTA_COMPRA);
    assert(partida_aceitar(p, o.id) == ACAO_OK);       /* J3 vende */

    while (!partida_encerrada(p)) {
        todos_passam(p);
    }
    assert(mesa_todas_reveladas(partida_mesa(p)));
    assert(partida_rodada(p) == MESA_TAM);
    assert(partida_passar(p) == ERRO_JOGO_ENCERRADO);
    assert(partida_ofertar(p, OFERTA_VENDA, 40) == ERRO_JOGO_ENCERRADO);

    soma = mesa_soma(partida_mesa(p));
    assert(partida_jogador(p, 0)->pontos == 46 - soma);
    assert(partida_jogador(p, 1)->pontos == soma - 46);
    assert(partida_jogador(p, 2)->pontos == soma - 40);
    assert(partida_jogador(p, 3)->pontos == 40 - soma);

    /* Soma zero: ninguém cria pontos, eles só mudam de mão */
    for (j = 0; j < 4; j++) {
        total += partida_jogador(p, j)->pontos;
    }
    assert(total == 0);

    /* Classificação (Insertion Sort): todos aparecem uma vez, em ordem
     * decrescente de pontos, e a posição bate com a ordem */
    {
        int ordem[MAX_JOGADORES], visto[MAX_JOGADORES] = {0}, k;
        assert(partida_classificacao(p, ordem) == 4);
        for (k = 0; k < 4; k++) {
            assert(ordem[k] >= 0 && ordem[k] < 4 && !visto[ordem[k]]);
            visto[ordem[k]] = 1;
            if (k > 0) {
                assert(partida_jogador(p, ordem[k - 1])->pontos >=
                       partida_jogador(p, ordem[k])->pontos);
            }
        }
        assert(partida_posicao(p, ordem[0]) == 1);
        /* J2 comprou a 40 e J1 a 46: J2 sempre fica à frente de J1 */
        assert(partida_posicao(p, 2) < partida_posicao(p, 1));
    }

    /* Vencedores: são exatamente os jogadores com a maior pontuação.
     * Calcula o máximo e quantos chegaram nele, sem usar partida_vencedores,
     * e confere que a função devolve esses mesmos jogadores. */
    {
        int maximo = partida_jogador(p, 0)->pontos, com_maximo = 0, k;
        for (j = 1; j < 4; j++) {
            if (partida_jogador(p, j)->pontos > maximo) {
                maximo = partida_jogador(p, j)->pontos;
            }
        }
        for (j = 0; j < 4; j++) {
            if (partida_jogador(p, j)->pontos == maximo) {
                com_maximo++;
            }
        }
        n = partida_vencedores(p, ids);
        assert(n == com_maximo);
        for (k = 0; k < n; k++) {
            assert(ids[k] >= 0 && ids[k] < 4);
            assert(partida_jogador(p, ids[k])->pontos == maximo);
        }
        /* J1 comprou a 46 e J2 a 40: J1 sempre faz menos que J2, nunca vence */
        for (k = 0; k < n; k++) {
            assert(ids[k] != 1);
        }
    }
    partida_libera(p);
}

static void testa_empate_sem_negocios(void) {
    Partida *p = partida_cria(3, 8);
    int ids[MAX_JOGADORES];
    while (!partida_encerrada(p)) {
        todos_passam(p);
    }
    /* Sem contratos, todos ficam com 0 e empatam */
    assert(partida_vencedores(p, ids) == 3);
    /* Empate: a ordenação é estável, então a ordem dos IDs se mantém,
     * e todos ficam em 1º lugar */
    {
        int ordem[MAX_JOGADORES];
        partida_classificacao(p, ordem);
        assert(ordem[0] == 0 && ordem[1] == 1 && ordem[2] == 2);
        assert(partida_posicao(p, 0) == 1 && partida_posicao(p, 2) == 1);
    }
    partida_libera(p);
}

int main(void) {
    testa_criacao();
    testa_fluxo_oferta_aceite();
    testa_recusas();
    testa_limite_contratos();
    testa_limite_acoes();
    testa_fim_de_rodada();
    testa_partida_completa();
    testa_empate_sem_negocios();
    printf("teste_partida: OK\n");
    return 0;
}
