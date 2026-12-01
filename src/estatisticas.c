/* estatisticas.c - destaques do fim da partida */
#include <stdlib.h>
#include "estatisticas.h"

/* Índice do maior valor de v[0..n-1], ou SEM_DESTAQUE se o maior for 0 ou
 * se dois ou mais jogadores empatarem no maior valor. */
static int lider(const int v[], int n) {
    int j, melhor = 0, quem = SEM_DESTAQUE, empatou = 0;
    for (j = 0; j < n; j++) {
        if (v[j] > melhor) {
            melhor = v[j];
            quem = j;
            empatou = 0;
        } else if (v[j] == melhor && melhor > 0) {
            empatou = 1;
        }
    }
    return empatou ? SEM_DESTAQUE : quem;
}

Estatisticas estatisticas_calcula(const Partida *p) {
    const ListaContratos *lc = partida_contratos(p);
    const Replay *r = partida_replay(p);
    int soma = mesa_soma(partida_mesa(p));
    int n = partida_num_jogadores(p);
    int i, j;
    Estatisticas e;
    Jogada *jogadas;

    e.contratos = contratos_total(lc);
    e.jogadas = replay_total(r);
    e.melhor_jogador = e.pior_jogador = SEM_DESTAQUE;
    e.melhor_resultado = e.pior_resultado = 0;
    e.melhor_contrato = e.pior_contrato = SEM_DESTAQUE;
    for (j = 0; j < MAX_JOGADORES; j++) {
        e.contratos_de[j] = 0;
        e.ofertas_de[j] = 0;
    }

    /* contratos: cada um tem um lado que ganha e outro que perde o mesmo tanto */
    for (i = 0; i < e.contratos; i++) {
        const Contrato *c = contratos_get(lc, i);
        int rc = contrato_resultado(c, c->comprador, soma);   /* resultado do comprador */
        int ganhou = rc >= 0 ? c->comprador : c->vendedor;
        int perdeu = rc >= 0 ? c->vendedor : c->comprador;
        int valor = abs(rc);

        e.contratos_de[c->comprador]++;
        e.contratos_de[c->vendedor]++;
        if (valor > 0 && (e.melhor_jogador == SEM_DESTAQUE || valor > e.melhor_resultado)) {
            e.melhor_jogador = ganhou;
            e.melhor_resultado = valor;
            e.melhor_contrato = i;
        }
        if (valor > 0 && (e.pior_jogador == SEM_DESTAQUE || -valor < e.pior_resultado)) {
            e.pior_jogador = perdeu;
            e.pior_resultado = -valor;
            e.pior_contrato = i;
        }
    }
    e.mais_negociou = lider(e.contratos_de, n);

    /* ofertas: percorre a fila de jogadas */
    jogadas = malloc((e.jogadas > 0 ? e.jogadas : 1) * sizeof(Jogada));
    if (jogadas != NULL) {
        replay_copia(r, jogadas, e.jogadas);
        for (i = 0; i < e.jogadas; i++) {
            if (jogadas[i].tipo == JOGADA_OFERTA) {
                e.ofertas_de[jogadas[i].jogador]++;
            }
        }
        free(jogadas);
    }
    e.mais_ofertou = lider(e.ofertas_de, n);
    return e;
}
