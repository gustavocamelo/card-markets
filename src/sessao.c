/* sessao.c - implementação do TAD Sessao (placar acumulado) */
#include <stdio.h>
#include <string.h>
#include "sessao.h"
#include "ordenacao.h"

void sessao_inicia(Sessao *s, int num_jogadores, const int lugar[]) {
    int j;
    s->num_jogadores = num_jogadores;
    s->partidas = 0;
    for (j = 0; j < MAX_JOGADORES; j++) {
        s->lugar[j] = (j < num_jogadores) ? lugar[j] : LUGAR_HUMANO;
        s->pontos[j] = 0;
        s->vitorias[j] = 0;
        sessao_define_nome(s, j, "");
    }
}

void sessao_define_nome(Sessao *s, int jogador, const char *nome) {
    char limpo[SESSAO_TAM_NOME];
    int n = 0, inicio = 0, fim, i;

    /* pula espaços do começo */
    while (nome[inicio] == ' ') inicio++;
    /* copia trocando quebras de linha e tabulação por espaço */
    for (i = inicio; nome[i] != '\0' && n < SESSAO_TAM_NOME - 1; i++) {
        char c = nome[i];
        limpo[n++] = (c == '\n' || c == '\r' || c == '\t') ? ' ' : c;
    }
    /* se cortou no meio de uma letra acentuada (UTF-8), volta até o começo dela */
    if (nome[i] != '\0') {
        while (n > 0 && (limpo[n - 1] & 0xC0) == 0x80) n--;   /* bytes de continuação */
        if (n > 0 && (limpo[n - 1] & 0xC0) == 0xC0) n--;      /* byte inicial sem o resto */
    }
    /* tira espaços do fim */
    fim = n;
    while (fim > 0 && limpo[fim - 1] == ' ') fim--;
    limpo[fim] = '\0';

    if (fim == 0) {
        snprintf(s->nome[jogador], SESSAO_TAM_NOME, "Jogador %d", jogador + 1);
    } else {
        strcpy(s->nome[jogador], limpo);
    }
}

void sessao_descreve(const Sessao *s, const Jogada *j, char *texto, int tam) {
    const char *contraparte = (j->contraparte >= 0) ? s->nome[j->contraparte] : "";
    replay_descreve(j, s->nome[j->jogador], contraparte, s->lugar[j->jogador] != LUGAR_HUMANO,
                    texto, tam);
}

int sessao_registra(Sessao *s, const Partida *p) {
    int venc[MAX_JOGADORES], n, j;
    if (!partida_encerrada(p)) {
        return 0;
    }
    for (j = 0; j < s->num_jogadores; j++) {
        s->pontos[j] += partida_jogador(p, j)->pontos;
    }
    n = partida_vencedores(p, venc);
    for (j = 0; j < n; j++) {
        s->vitorias[venc[j]]++;
    }
    s->partidas++;
    return 1;
}

void sessao_classificacao(const Sessao *s, int ordem[MAX_JOGADORES]) {
    ordena_por_pontos(s->pontos, s->vitorias, s->num_jogadores, ordem);
}
