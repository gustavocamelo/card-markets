/* historico.h - interface do TAD Historico
 *
 * Guarda as últimas jogadas da partida, para mostrar na tela.
 *
 * Estrutura: FILA CIRCULAR em vetor, com capacidade fixa.
 *   - uma jogada nova entra no fim da fila (enfileirar);
 *   - quando a fila está cheia, a jogada mais antiga sai do início
 *     (desenfileirar) para abrir espaço.
 * Os índices "dão a volta" no vetor com o operador %, então nenhuma linha
 * precisa ser deslocada: inserir é O(1).
 *
 *   capacidade 4, depois de 6 jogadas (A..F):
 *
 *       linhas: [ E | F | C | D ]      inicio = 2 (C é a mais antiga)
 *                         ^inicio       total  = 4
 */
#ifndef HISTORICO_H
#define HISTORICO_H

#define HISTORICO_CAP        8     /* quantas jogadas ficam guardadas */
#define HISTORICO_TAM_LINHA  128   /* tamanho máximo de cada texto */

typedef struct {
    char linhas[HISTORICO_CAP][HISTORICO_TAM_LINHA];
    int inicio;   /* posição da jogada mais antiga */
    int total;    /* quantas jogadas estão guardadas (0 a HISTORICO_CAP) */
} Historico;

/* Deixa o histórico vazio. */
void historico_inicia(Historico *h);

/* Enfileira uma jogada. Se a fila estiver cheia, descarta a mais antiga.
 * Textos maiores que HISTORICO_TAM_LINHA - 1 são cortados. O(1). */
void historico_adiciona(Historico *h, const char *texto);

/* Saída: quantas jogadas estão guardadas. */
int historico_total(const Historico *h);

/* Acesso por ordem de chegada: i = 0 é a mais antiga, i = total - 1 a mais
 * recente. Saída: o texto, ou NULL se i estiver fora da faixa. O(1). */
const char *historico_linha(const Historico *h, int i);

/* Acesso de trás para frente: i = 0 é a mais recente.
 * Saída: o texto, ou NULL se i estiver fora da faixa. O(1). */
const char *historico_recente(const Historico *h, int i);

#endif
