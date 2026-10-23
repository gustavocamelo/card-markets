/* contrato.h - interface do TAD Contrato
 *
 * Um contrato é um negócio fechado: um comprador, um vendedor e um preço.
 * No fim do jogo ele vale a soma das 8 cartas da mesa.
 *
 * Estrutura: VETOR de contratos, com o ID sendo o próprio índice.
 * Contratos nunca são removidos durante a partida e todos são percorridos
 * na liquidação. Como cada jogador tem no máximo 5 contratos e cada contrato
 * envolve 2 jogadores, existem no máximo 4 x 5 / 2 = 10 contratos.
 */
#ifndef CONTRATO_H
#define CONTRATO_H

#define MAX_CONTRATOS 10

typedef struct {
    int comprador;  /* ID do jogador que comprou */
    int vendedor;   /* ID do jogador que vendeu */
    int preco;      /* preço combinado */
} Contrato;

typedef struct {
    Contrato itens[MAX_CONTRATOS];
    int total;      /* quantos contratos já foram criados */
} ListaContratos;

/* Deixa a lista vazia. */
void contratos_inicia(ListaContratos *lc);

/* Cria um contrato na próxima posição livre. O(1).
 * Saída: o ID do novo contrato, ou -1 se o vetor estiver cheio. */
int contratos_cria(ListaContratos *lc, int comprador, int vendedor, int preco);

/* Saída: quantos contratos existem. */
int contratos_total(const ListaContratos *lc);

/* Acesso direto pelo ID. O(1).
 * Saída: ponteiro para o contrato, ou NULL se o ID não existir. */
const Contrato *contratos_get(const ListaContratos *lc, int id);

/* Pontos que o contrato dá a um jogador, dado o valor final (soma das cartas).
 * Comprador ganha soma - preço; vendedor ganha preço - soma; quem não
 * participa do contrato ganha 0. O resultado pode ser negativo. */
int contrato_resultado(const Contrato *c, int jogador, int soma);

#endif
