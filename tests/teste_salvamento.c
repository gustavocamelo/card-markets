/* teste_salvamento.c - testes da sessão, da ordenação e do salvamento */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "bot.h"
#include "salvamento.h"
#include "ordenacao.h"

#define ARQ "build/teste_salvo.txt"

static void joga_bots(Partida *p, int max_jogadas) {
    char d[128];
    int k = 0;
    while (!partida_encerrada(p) && k < max_jogadas) {
        bot_joga(p, (NivelBot) (partida_vez(p) % NUM_NIVEIS), d, sizeof(d));
        k++;
    }
}

int main(void) {
    int lugares[4] = {LUGAR_HUMANO, 0, 1, 2};
    int ordem[4], j;
    Sessao s, lida;
    FILE *f;

    /* 1. Ordenação: maior primeiro, desempate por vitórias, depois estável */
    {
        int pts[4] = {3, 10, 3, -2}, vit[4] = {0, 1, 2, 0};
        ordena_por_pontos(pts, NULL, 4, ordem);
        assert(ordem[0] == 1 && ordem[1] == 0 && ordem[2] == 2 && ordem[3] == 3);  /* estável */
        ordena_por_pontos(pts, vit, 4, ordem);
        assert(ordem[0] == 1 && ordem[1] == 2 && ordem[2] == 0 && ordem[3] == 3);  /* desempate */
    }

    /* 2. Sessão: soma pontos e vitórias de várias partidas */
    sessao_inicia(&s, 4, lugares);
    for (j = 0; j < 3; j++) {
        Partida *p = partida_cria(4, 70 + j);
        assert(sessao_registra(&s, p) == 0);    /* não acabou: não conta */
        joga_bots(p, 100000);
        assert(sessao_registra(&s, p) == 1);
        partida_libera(p);
    }
    assert(s.partidas == 3);
    assert(s.pontos[0] + s.pontos[1] + s.pontos[2] + s.pontos[3] == 0);  /* soma zero */
    assert(s.vitorias[0] + s.vitorias[1] + s.vitorias[2] + s.vitorias[3] >= 3);
    sessao_classificacao(&s, ordem);
    assert(s.pontos[ordem[0]] >= s.pontos[ordem[1]] && s.pontos[ordem[1]] >= s.pontos[ordem[2]]);

    /* 3. Salvar no meio, carregar e continuar: a partida carregada é igual
     *    à original e termina com o mesmo placar */
    {
        Partida *orig = partida_cria(4, 4242), *carregada;
        int i;
        joga_bots(orig, 37);
        assert(!partida_encerrada(orig));
        assert(salvamento_grava(ARQ, &s, orig) == 1);
        assert(salvamento_existe(ARQ));

        carregada = salvamento_carrega(ARQ, &lida);
        assert(carregada != NULL);
        assert(lida.num_jogadores == 4 && lida.partidas == s.partidas);
        for (i = 0; i < 4; i++) {
            assert(lida.lugar[i] == s.lugar[i] && lida.pontos[i] == s.pontos[i]);
            assert(lida.vitorias[i] == s.vitorias[i]);
        }
        assert(partida_vez(carregada) == partida_vez(orig));
        assert(partida_rodada(carregada) == partida_rodada(orig));
        assert(contratos_total(partida_contratos(carregada)) == contratos_total(partida_contratos(orig)));
        assert(mercado_quantidade(partida_mercado(carregada), OFERTA_VENDA) ==
               mercado_quantidade(partida_mercado(orig), OFERTA_VENDA));
        assert(replay_total(partida_replay(carregada)) == replay_total(partida_replay(orig)));

        joga_bots(orig, 100000);
        joga_bots(carregada, 100000);
        for (i = 0; i < 4; i++) {
            assert(partida_jogador(orig, i)->pontos == partida_jogador(carregada, i)->pontos);
        }
        partida_libera(orig);
        partida_libera(carregada);
    }

    /* 4. Histórico refeito a partir do replay: a última linha bate com a
     *    última jogada, e as linhas de fim de rodada aparecem */
    {
        Partida *p = partida_cria(3, 77);
        Historico h;
        Jogada ult;
        char esperado[HISTORICO_TAM_LINHA];
        int lug[3] = {LUGAR_HUMANO, 1, 1}, k, achou_fim = 0;
        Sessao s3;
        sessao_inicia(&s3, 3, lug);
        assert(partida_ofertar(p, OFERTA_VENDA, 46) == ACAO_OK);
        assert(partida_passar(p) == ACAO_OK);
        assert(partida_passar(p) == ACAO_OK);
        assert(partida_passar(p) == ACAO_OK);   /* 3 passes: fim da rodada 1 */
        salvamento_refaz_historico(p, &s3, &h);
        replay_jogada(partida_replay(p), 3, &ult);
        sessao_descreve(&s3, &ult, esperado, sizeof(esperado));
        assert(strcmp(historico_recente(&h, 1), esperado) == 0);  /* antes do "Fim da rodada" */
        assert(historico_total(&h) == 5);       /* 4 jogadas + fim de rodada */
        for (k = 0; k < historico_total(&h); k++) {
            if (historico_linha(&h, k)[0] == 'F') achou_fim = 1;
        }
        assert(achou_fim);
        assert(historico_linha(&h, 3) != NULL);
        {
            /* a segunda jogada é do jogador 2, que é computador */
            const char *l = historico_linha(&h, 1);
            assert(l[0] == 'J' && l[10] == '(');   /* "Jogador 2 (computador) passou." */
        }
        partida_libera(p);
    }

    /* 5. Arquivos ruins não travam o jogo: devolvem NULL */
    assert(salvamento_carrega("build/nao_existe.txt", &lida) == NULL);
    f = fopen(ARQ, "w");
    fprintf(f, "isso nao e um jogo salvo\n");
    fclose(f);
    assert(salvamento_carrega(ARQ, &lida) == NULL);
    f = fopen(ARQ, "w");   /* jogada fora de ordem: o jogador 2 não joga primeiro */
    fprintf(f, "CARDMARKETS 1\njogadores 3\nlugares -1 1 1\nsessao 0\npontos 0 0 0\n"
               "vitorias 0 0 0\nsemente 5\njogadas 1\nP 2\n");
    fclose(f);
    assert(salvamento_carrega(ARQ, &lida) == NULL);
    f = fopen(ARQ, "w");   /* aceitar uma oferta que não existe */
    fprintf(f, "CARDMARKETS 1\njogadores 3\nlugares -1 1 1\nsessao 0\npontos 0 0 0\n"
               "vitorias 0 0 0\nsemente 5\njogadas 1\nA 0 99\n");
    fclose(f);
    assert(salvamento_carrega(ARQ, &lida) == NULL);

    /* 6. Apagar */
    assert(salvamento_apaga(ARQ) == 1);
    assert(!salvamento_existe(ARQ));

    printf("teste_salvamento: OK\n");
    return 0;
}
