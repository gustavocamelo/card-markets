/* salvamento.c - grava e carrega a sessão e a partida em arquivo texto */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "salvamento.h"

#define VERSAO_ARQUIVO 2   /* 2: com nomes; a 1 (sem nomes) ainda é lida */
#define MAX_JOGADAS_ARQUIVO 100000   /* limite de segurança contra arquivo estranho */

static void grava_vetor(FILE *f, const char *nome, const int v[], int n) {
    int j;
    fprintf(f, "%s", nome);
    for (j = 0; j < n; j++) {
        fprintf(f, " %d", v[j]);
    }
    fprintf(f, "\n");
}

int salvamento_grava(const char *arquivo, const Sessao *s, const Partida *p) {
    const Replay *r = partida_replay(p);
    int n = replay_total(r), i, ok;
    Jogada *jogadas;
    FILE *f = fopen(arquivo, "w");

    if (f == NULL) {
        return 0;
    }
    fprintf(f, "CARDMARKETS %d\n", VERSAO_ARQUIVO);
    fprintf(f, "jogadores %d\n", s->num_jogadores);
    grava_vetor(f, "lugares", s->lugar, s->num_jogadores);
    fprintf(f, "sessao %d\n", s->partidas);
    grava_vetor(f, "pontos", s->pontos, s->num_jogadores);
    grava_vetor(f, "vitorias", s->vitorias, s->num_jogadores);
    for (i = 0; i < s->num_jogadores; i++) {
        fprintf(f, "nome %s\n", s->nome[i]);   /* o resto da linha é o nome */
    }
    fprintf(f, "semente %u\n", partida_semente(p));
    fprintf(f, "jogadas %d\n", n);

    /* percorre a fila de jogadas do início ao fim */
    jogadas = malloc((n > 0 ? n : 1) * sizeof(Jogada));
    if (jogadas == NULL) {
        fclose(f);
        return 0;
    }
    replay_copia(r, jogadas, n);
    for (i = 0; i < n; i++) {
        const Jogada *j = &jogadas[i];
        switch (j->tipo) {
            case JOGADA_OFERTA:  fprintf(f, "O %d %d %d\n", j->jogador, (int) j->oferta, j->preco); break;
            case JOGADA_ACEITE:  fprintf(f, "A %d %d\n", j->jogador, j->id_oferta); break;
            case JOGADA_CANCELA: fprintf(f, "C %d %d\n", j->jogador, j->id_oferta); break;
            case JOGADA_PASSE:   fprintf(f, "P %d\n", j->jogador); break;
        }
    }
    free(jogadas);
    ok = (ferror(f) == 0);
    if (fclose(f) != 0) ok = 0;
    return ok;
}

/* Lê "nome v1 v2 ... vn". Saída: 1 se leu tudo. */
static int le_vetor(FILE *f, const char *nome, int v[], int n) {
    char lido[32];
    int j;
    if (fscanf(f, "%31s", lido) != 1) return 0;
    for (j = 0; nome[j] != '\0' || lido[j] != '\0'; j++) {
        if (nome[j] != lido[j]) return 0;   /* rótulo diferente do esperado */
    }
    for (j = 0; j < n; j++) {
        if (fscanf(f, "%d", &v[j]) != 1) return 0;
    }
    return 1;
}

static int le_numero(FILE *f, const char *nome, int *v) {
    return le_vetor(f, nome, v, 1);
}

/* Lê uma jogada do arquivo. Saída: 1 se leu uma jogada válida. */
static int le_jogada(FILE *f, Jogada *jg) {
    char tipo[4];
    int oferta = 0;

    jg->oferta = OFERTA_COMPRA;
    jg->preco = 0;
    jg->id_oferta = -1;
    jg->contraparte = -1;
    jg->rodada = 0;
    if (fscanf(f, "%3s %d", tipo, &jg->jogador) != 2) return 0;
    switch (tipo[0]) {
        case 'O':
            jg->tipo = JOGADA_OFERTA;
            if (fscanf(f, "%d %d", &oferta, &jg->preco) != 2) return 0;
            if (oferta != 0 && oferta != 1) return 0;
            jg->oferta = (TipoOferta) oferta;
            return 1;
        case 'A':
            jg->tipo = JOGADA_ACEITE;
            return fscanf(f, "%d", &jg->id_oferta) == 1;
        case 'C':
            jg->tipo = JOGADA_CANCELA;
            return fscanf(f, "%d", &jg->id_oferta) == 1;
        case 'P':
            jg->tipo = JOGADA_PASSE;
            return 1;
    }
    return 0;   /* letra desconhecida */
}

/* Lê o arquivo inteiro: sessão em *s, semente e jogadas em r.
 * Saída: 1 se tudo foi lido sem erro. */
static int le_arquivo(FILE *f, Sessao *s, Replay *r, unsigned int *semente) {
    char palavra[32];
    int versao, num, n, i, j;
    Jogada jg;

    /* cabeçalho */
    if (fscanf(f, "%31s %d", palavra, &versao) != 2 || versao < 1 || versao > VERSAO_ARQUIVO) return 0;
    if (!le_numero(f, "jogadores", &num) || num < MIN_JOGADORES || num > MAX_JOGADORES) return 0;

    /* sessão */
    s->num_jogadores = num;
    for (j = 0; j < MAX_JOGADORES; j++) {
        s->lugar[j] = LUGAR_HUMANO;
        s->pontos[j] = s->vitorias[j] = 0;
        sessao_define_nome(s, j, "");
    }
    if (!le_vetor(f, "lugares", s->lugar, num)) return 0;
    for (j = 0; j < num; j++) {
        if (s->lugar[j] < LUGAR_HUMANO || s->lugar[j] > 2) return 0;
    }
    if (!le_numero(f, "sessao", &s->partidas) || s->partidas < 0) return 0;
    if (!le_vetor(f, "pontos", s->pontos, num)) return 0;
    if (!le_vetor(f, "vitorias", s->vitorias, num)) return 0;
    if (versao >= 2) {
        for (j = 0; j < num; j++) {
            char linha[64];
            size_t n;
            if (fscanf(f, "%31s", palavra) != 1 || strcmp(palavra, "nome") != 0) return 0;
            if (fgets(linha, sizeof(linha), f) == NULL) return 0;
            n = strlen(linha);
            while (n > 0 && (linha[n - 1] == '\n' || linha[n - 1] == '\r')) linha[--n] = '\0';
            sessao_define_nome(s, j, linha);
        }
    }

    /* partida atual: semente e jogadas */
    if (fscanf(f, "%31s %u", palavra, semente) != 2) return 0;
    if (!le_numero(f, "jogadas", &n) || n < 0 || n > MAX_JOGADAS_ARQUIVO) return 0;
    for (i = 0; i < n; i++) {
        if (!le_jogada(f, &jg) || !replay_adiciona(r, jg)) return 0;
    }
    return 1;
}

Partida *salvamento_carrega(const char *arquivo, Sessao *s) {
    FILE *f = fopen(arquivo, "r");
    Replay *r;
    Partida *p = NULL;
    unsigned int semente = 0;

    if (f == NULL) {
        return NULL;   /* não existe */
    }
    r = replay_cria();
    if (r != NULL && le_arquivo(f, s, r, &semente)) {
        /* recria a partida: cada jogada passa de novo pelas regras */
        p = partida_reconstroi(s->num_jogadores, semente, r, replay_total(r));
    }
    replay_libera(r);
    fclose(f);
    return p;   /* NULL se o arquivo estava corrompido */
}

void salvamento_texto_fim_rodada(const Partida *p, int rodada, char *texto, int tam) {
    snprintf(texto, tam, "Fim da rodada %d: carta revelada = %d. Ofertas abertas canceladas.",
             rodada, partida_mesa(p)->pos[rodada - 1].valor);
}

void salvamento_refaz_historico(const Partida *p, const Sessao *s, Historico *h) {
    const Replay *r = partida_replay(p);
    int n = replay_total(r), i, fim_ultima;
    Jogada *jogadas = malloc((n > 0 ? n : 1) * sizeof(Jogada));
    char texto[HISTORICO_TAM_LINHA];

    historico_inicia(h);
    if (jogadas == NULL) {
        return;
    }
    replay_copia(r, jogadas, n);
    for (i = 0; i < n; i++) {
        sessao_descreve(s, &jogadas[i], texto, sizeof(texto));
        historico_adiciona(h, texto);
        /* a rodada acabou depois desta jogada se a próxima é de outra rodada,
         * ou se foi a última jogada e a partida já avançou ou terminou */
        if (i + 1 < n) {
            fim_ultima = jogadas[i + 1].rodada > jogadas[i].rodada;
        } else {
            fim_ultima = mesa_num_reveladas(partida_mesa(p)) >= jogadas[i].rodada;
        }
        if (fim_ultima) {
            salvamento_texto_fim_rodada(p, jogadas[i].rodada, texto, sizeof(texto));
            historico_adiciona(h, texto);
        }
    }
    free(jogadas);
}

int salvamento_existe(const char *arquivo) {
    FILE *f = fopen(arquivo, "r");
    if (f == NULL) return 0;
    fclose(f);
    return 1;
}

int salvamento_apaga(const char *arquivo) {
    return remove(arquivo) == 0;
}
