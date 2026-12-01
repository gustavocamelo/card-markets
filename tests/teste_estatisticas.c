/* teste_estatisticas.c - testes dos destaques do fim de jogo e dos nomes */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "estatisticas.h"
#include "sessao.h"
#include "salvamento.h"

int main(void) {
    /* 1. Partida sem negócios: nenhum destaque */
    {
        Partida *p = partida_cria(3, 3);
        Estatisticas e;
        while (!partida_encerrada(p)) partida_passar(p);
        e = estatisticas_calcula(p);
        assert(e.contratos == 0 && e.melhor_jogador == SEM_DESTAQUE);
        assert(e.pior_jogador == SEM_DESTAQUE && e.mais_negociou == SEM_DESTAQUE);
        assert(e.mais_ofertou == SEM_DESTAQUE && e.jogadas > 0);
        partida_libera(p);
    }

    /* 2. Dois contratos com preços bem diferentes: o mais distante da soma
     *    é o melhor negócio para um lado e o pior para o outro */
    {
        Partida *p = partida_cria(3, 4);
        Oferta o[1];
        Estatisticas e;
        int soma, r0, r1, maior;

        assert(partida_ofertar(p, OFERTA_VENDA, 20) == ACAO_OK);     /* J0 vende a 20 */
        mercado_lista(partida_mercado(p), OFERTA_VENDA, o, 1);
        assert(partida_aceitar(p, o[0].id) == ACAO_OK);              /* J1 compra */
        assert(partida_ofertar(p, OFERTA_COMPRA, 44) == ACAO_OK);    /* J2 compra a 44 */
        mercado_lista(partida_mercado(p), OFERTA_COMPRA, o, 1);
        assert(partida_aceitar(p, o[0].id) == ACAO_OK);              /* J0 vende */
        while (!partida_encerrada(p)) partida_passar(p);

        e = estatisticas_calcula(p);
        soma = mesa_soma(partida_mesa(p));
        r0 = soma - 20;                     /* resultado de J1 no contrato 0 */
        r1 = soma - 44;                     /* resultado de J2 no contrato 1 */
        maior = (r0 < 0 ? -r0 : r0) >= (r1 < 0 ? -r1 : r1) ? 0 : 1;
        assert(e.contratos == 2);
        assert(e.melhor_contrato == maior && e.pior_contrato == maior);
        assert(e.melhor_resultado == -e.pior_resultado && e.melhor_resultado > 0);
        assert(e.contratos_de[0] == 2 && e.contratos_de[1] == 1 && e.contratos_de[2] == 1);
        assert(e.mais_negociou == 0);       /* J0 fechou 2 contratos */
        assert(e.ofertas_de[0] == 1 && e.ofertas_de[2] == 1);
        assert(e.mais_ofertou == SEM_DESTAQUE);   /* empate entre J0 e J2 */
        partida_libera(p);
    }

    /* 3. Nomes: limpeza, limite de tamanho sem cortar acento, nome padrão */
    {
        Sessao s;
        int lug[3] = {LUGAR_HUMANO, LUGAR_HUMANO, 1};
        sessao_inicia(&s, 3, lug);
        assert(strcmp(s.nome[1], "Jogador 2") == 0);
        sessao_define_nome(&s, 0, "  Ana  ");
        assert(strcmp(s.nome[0], "Ana") == 0);
        sessao_define_nome(&s, 1, "   ");
        assert(strcmp(s.nome[1], "Jogador 2") == 0);
        /* 22 letras "a" + "é" (2 bytes) não cabe inteiro em 23 bytes: o "é" sai inteiro */
        sessao_define_nome(&s, 2, "aaaaaaaaaaaaaaaaaaaaaa\xc3\xa9");
        assert(strlen(s.nome[2]) == 22);
        sessao_define_nome(&s, 2, "Jos\xc3\xa9\nSilva");
        assert(strcmp(s.nome[2], "Jos\xc3\xa9 Silva") == 0);
    }

    /* 4. Nomes vão para o arquivo e voltam; arquivo da versão 1 ainda abre */
    {
        Sessao s, lida;
        int lug[3] = {LUGAR_HUMANO, 1, 2};
        Partida *p = partida_cria(3, 8), *q;
        FILE *f;
        sessao_inicia(&s, 3, lug);
        sessao_define_nome(&s, 0, "Maria Clara");
        assert(salvamento_grava("build/teste_nomes.txt", &s, p) == 1);
        q = salvamento_carrega("build/teste_nomes.txt", &lida);
        assert(q != NULL && strcmp(lida.nome[0], "Maria Clara") == 0);
        assert(strcmp(lida.nome[1], "Jogador 2") == 0);
        partida_libera(q);

        f = fopen("build/teste_nomes.txt", "w");   /* formato antigo, sem nomes */
        fprintf(f, "CARDMARKETS 1\njogadores 3\nlugares -1 1 1\nsessao 0\npontos 0 0 0\n"
                   "vitorias 0 0 0\nsemente 5\njogadas 1\nP 0\n");
        fclose(f);
        q = salvamento_carrega("build/teste_nomes.txt", &lida);
        assert(q != NULL && strcmp(lida.nome[0], "Jogador 1") == 0);
        partida_libera(q);
        partida_libera(p);
        salvamento_apaga("build/teste_nomes.txt");
    }

    printf("teste_estatisticas: OK\n");
    return 0;
}
