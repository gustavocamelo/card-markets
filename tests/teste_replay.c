/* teste_replay.c - testes do TAD Replay e da reconstrução de partidas */
#include <assert.h>
#include <stdio.h>
#include "bot.h"

/* Compara o estado visível de duas partidas. */
static void mesmas(const Partida *a, const Partida *b) {
    int j, i;
    Oferta va[40], vb[40];
    int na, nb;

    assert(partida_vez(a) == partida_vez(b));
    assert(partida_rodada(a) == partida_rodada(b));
    assert(partida_encerrada(a) == partida_encerrada(b));
    assert(partida_passes_seguidos(a) == partida_passes_seguidos(b));
    assert(mesa_num_reveladas(partida_mesa(a)) == mesa_num_reveladas(partida_mesa(b)));
    assert(mesa_soma(partida_mesa(a)) == mesa_soma(partida_mesa(b)));
    for (i = 0; i < MESA_TAM; i++) {
        assert(partida_mesa(a)->pos[i].valor == partida_mesa(b)->pos[i].valor);
        assert(partida_mesa(a)->pos[i].visto_por == partida_mesa(b)->pos[i].visto_por);
    }
    assert(contratos_total(partida_contratos(a)) == contratos_total(partida_contratos(b)));
    for (j = 0; j < partida_num_jogadores(a); j++) {
        assert(partida_jogador(a, j)->pontos == partida_jogador(b, j)->pontos);
        assert(partida_jogador(a, j)->num_contratos == partida_jogador(b, j)->num_contratos);
        assert(partida_jogador(a, j)->acoes == partida_jogador(b, j)->acoes);
    }
    for (i = 0; i < 2; i++) {
        TipoOferta t = i == 0 ? OFERTA_COMPRA : OFERTA_VENDA;
        na = mercado_lista(partida_mercado(a), t, va, 40);
        nb = mercado_lista(partida_mercado(b), t, vb, 40);
        assert(na == nb);
        for (j = 0; j < na; j++) {
            assert(va[j].id == vb[j].id && va[j].preco == vb[j].preco);
        }
    }
}

int main(void) {
    Replay *r = replay_cria();
    Jogada j = {JOGADA_OFERTA, 0, 1, OFERTA_VENDA, 44, -1, -1}, saida;
    Jogada v[10];
    int i, passos;
    char d[128];

    /* 1. Fila: vazia, enfileira e mantém a ordem (FIFO) */
    assert(r != NULL && replay_total(r) == 0);
    assert(replay_jogada(r, 0, &saida) == 0);
    for (i = 0; i < 5; i++) {
        j.preco = 40 + i;
        assert(replay_adiciona(r, j) == 1);
    }
    assert(replay_total(r) == 5);
    assert(replay_jogada(r, 0, &saida) == 1 && saida.preco == 40);
    assert(replay_jogada(r, 4, &saida) == 1 && saida.preco == 44);
    assert(replay_jogada(r, 5, &saida) == 0);
    assert(replay_copia(r, v, 3) == 3 && v[2].preco == 42);
    assert(replay_copia(r, v, 10) == 5);
    replay_libera(r);

    /* 2. A partida registra cada jogada, com quem jogou e o que fez */
    {
        Partida *p = partida_cria(3, 9);
        Oferta o[1];
        assert(partida_ofertar(p, OFERTA_VENDA, 7) == ERRO_PRECO_INVALIDO);
        assert(replay_total(partida_replay(p)) == 0);       /* recusada: não entra */
        assert(partida_ofertar(p, OFERTA_VENDA, 46) == ACAO_OK);
        mercado_lista(partida_mercado(p), OFERTA_VENDA, o, 1);
        assert(partida_aceitar(p, o[0].id) == ACAO_OK);
        assert(partida_passar(p) == ACAO_OK);
        assert(replay_total(partida_replay(p)) == 3);
        replay_jogada(partida_replay(p), 0, &saida);
        assert(saida.tipo == JOGADA_OFERTA && saida.jogador == 0 && saida.preco == 46);
        replay_jogada(partida_replay(p), 1, &saida);
        assert(saida.tipo == JOGADA_ACEITE && saida.jogador == 1 && saida.contraparte == 0);
        assert(saida.id_oferta == o[0].id && saida.preco == 46);
        replay_jogada(partida_replay(p), 2, &saida);
        assert(saida.tipo == JOGADA_PASSE && saida.jogador == 2 && saida.rodada == 1);
        assert(partida_semente(p) == 9);
        partida_libera(p);
    }

    /* 3. Reconstruir: mesma semente + mesmas jogadas = mesma partida,
     *    em qualquer ponto do caminho. Testado em partidas inteiras de bots. */
    for (i = 1; i <= 40; i++) {
        Partida *p = partida_cria(3 + i % 2, 300 + i), *q;
        while (!partida_encerrada(p)) {
            bot_joga(p, (NivelBot) (partida_vez(p) % NUM_NIVEIS), d, sizeof(d));
        }
        /* partida inteira */
        q = partida_reconstroi(partida_num_jogadores(p), partida_semente(p),
                               partida_replay(p), replay_total(partida_replay(p)));
        assert(q != NULL);
        mesmas(p, q);
        partida_libera(q);
        /* metade da partida: igual a jogar de novo só até ali */
        passos = replay_total(partida_replay(p)) / 2;
        q = partida_reconstroi(partida_num_jogadores(p), partida_semente(p), partida_replay(p), passos);
        assert(q != NULL && !partida_encerrada(q));
        assert(replay_total(partida_replay(q)) == passos);
        partida_libera(q);
        /* zero passos: partida no início */
        q = partida_reconstroi(partida_num_jogadores(p), partida_semente(p), partida_replay(p), 0);
        assert(q != NULL && partida_rodada(q) == 1 && contratos_total(partida_contratos(q)) == 0);
        partida_libera(q);
        partida_libera(p);
    }

    /* 4. Jogada fora de ordem é recusada (arquivo corrompido) */
    {
        Partida *p = partida_cria(3, 1);
        Jogada errada = {JOGADA_PASSE, 2, 1, OFERTA_COMPRA, 0, -1, -1};  /* não é a vez do 2 */
        Replay *rr = replay_cria();
        assert(partida_aplica(p, &errada) == ERRO_JOGADA_INVALIDA);
        replay_adiciona(rr, errada);
        assert(partida_reconstroi(3, 1, rr, 1) == NULL);
        replay_libera(rr);
        partida_libera(p);
    }

    printf("teste_replay: OK\n");
    return 0;
}
