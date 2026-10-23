/* mercado.h - interface do TAD Mercado
 *
 * O mercado guarda as ofertas abertas, que todos os jogadores podem ver.
 *
 * Estrutura: duas LISTAS ENCADEADAS ORDENADAS por preço, como num livro de
 * ofertas de bolsa:
 *   - compras: do maior preço para o menor (a melhor compra fica no topo);
 *   - vendas:  do menor preço para o maior (a melhor venda fica no topo).
 * Ofertas com o mesmo preço ficam na ordem de chegada.
 *
 * Usamos lista encadeada porque as ofertas entram e saem de qualquer posição
 * (quando são aceitas ou canceladas), sem precisar deslocar as outras.
 *
 * Mercado é um TIPO OPACO: quem usa este módulo só tem um Mercado* e mexe
 * nele pelas funções abaixo. A struct de verdade está em mercado.c.
 */
#ifndef MERCADO_H
#define MERCADO_H

#define PRECO_MIN  8    /* menor soma possível das 8 cartas */
#define PRECO_MAX 80    /* maior soma possível das 8 cartas */

typedef enum {
    OFERTA_COMPRA,  /* o dono quer comprar: quem aceita, vende para ele */
    OFERTA_VENDA    /* o dono quer vender: quem aceita, compra dele */
} TipoOferta;

/* Cópia dos dados de uma oferta, usada para devolver ofertas a quem chama. */
typedef struct {
    int id;           /* identificador único da oferta */
    int jogador;      /* quem fez a oferta */
    TipoOferta tipo;
    int preco;
} Oferta;

typedef struct mercado Mercado;   /* tipo opaco */

/* Cria um mercado vazio (com malloc).
 * Saída: ponteiro para o mercado, ou NULL se faltar memória. */
Mercado *mercado_cria(void);

/* Libera o mercado e todas as ofertas que ainda estiverem nele. */
void mercado_libera(Mercado *m);

/* Insere uma oferta na posição certa da lista do seu tipo. O(n).
 * Saída: o ID da nova oferta, ou -1 se faltar memória. */
int mercado_adiciona(Mercado *m, int jogador, TipoOferta tipo, int preco);

/* Procura uma oferta pelo ID nas duas listas. O(n).
 * Saída: 1 e a cópia em *saida se achou; 0 se não existe. */
int mercado_busca(const Mercado *m, int id, Oferta *saida);

/* Tira uma oferta do mercado (aceita ou cancelada) e libera o nó. O(n).
 * Saída: 1 e a cópia em *saida se removeu; 0 se não existe.
 * saida pode ser NULL se a cópia não for necessária. */
int mercado_remove(Mercado *m, int id, Oferta *saida);

/* Saída: quantas ofertas do tipo estão abertas. */
int mercado_quantidade(const Mercado *m, TipoOferta tipo);

/* Copia as ofertas de um tipo, já na ordem do mercado, para um vetor.
 * Copia no máximo max ofertas. Saída: quantas foram copiadas. */
int mercado_lista(const Mercado *m, TipoOferta tipo, Oferta *vetor, int max);

/* Remove e libera todas as ofertas (fim da rodada). */
void mercado_limpa(Mercado *m);

#endif
