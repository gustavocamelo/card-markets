/* ordenacao.h - classificação de jogadores por pontos
 *
 * Usado pelo placar da partida e pelo placar acumulado da sessão.
 * Algoritmo: INSERTION SORT (Aula 12).
 *   - estável: em caso de empate, quem tem índice menor continua na frente;
 *   - O(n^2) no pior caso, mas aqui n <= 4 jogadores;
 *   - ordena no próprio vetor, sem memória extra.
 */
#ifndef ORDENACAO_H
#define ORDENACAO_H

/* Preenche ordem[0..n-1] com os índices 0..n-1, do maior para o menor
 * valor de pontos[]. Com pontos iguais, desempata por desempate[] (maior
 * primeiro), se desempate não for NULL; persistindo o empate, mantém a
 * ordem dos índices. */
void ordena_por_pontos(const int pontos[], const int desempate[], int n, int ordem[]);

#endif
