/* mercado.c - implementação do TAD Mercado (duas listas encadeadas ordenadas)
 *
 * Desenho de uma lista de vendas com 3 ofertas:
 *
 *   vendas -> [42] -> [46] -> [50] -> NULL
 *
 * Cada [ ] é um No alocado com malloc. O campo "prox" aponta para o próximo
 * nó; o último aponta para NULL.
 */
#include <stdlib.h>
#include "mercado.h"

typedef struct no {
    Oferta oferta;
    struct no *prox;
} No;

struct mercado {
    No *compras;     /* início da lista de compras (maior preço primeiro) */
    No *vendas;      /* início da lista de vendas (menor preço primeiro) */
    int proximo_id;  /* ID que a próxima oferta vai receber */
};

/* ---------- funções auxiliares (só usadas dentro deste arquivo) ---------- */

/* Devolve o endereço do ponteiro de início da lista do tipo pedido.
 * Usar o endereço (No **) permite alterar o início da lista. */
static No **inicio_da_lista(Mercado *m, TipoOferta tipo) {
    return (tipo == OFERTA_COMPRA) ? &m->compras : &m->vendas;
}

/* Diz se a oferta nova deve ficar ANTES do nó "atual" da lista.
 * Usa < e > estritos: com preço igual, a nova vai depois (ordem de chegada). */
static int vem_antes(const Oferta *nova, const No *atual) {
    if (nova->tipo == OFERTA_COMPRA) {
        return nova->preco > atual->oferta.preco;  /* compras: maior primeiro */
    }
    return nova->preco < atual->oferta.preco;      /* vendas: menor primeiro */
}

/* Libera todos os nós de uma lista. */
static void libera_lista(No *n) {
    No *prox;
    while (n != NULL) {
        prox = n->prox;   /* guarda o próximo ANTES de liberar o atual */
        free(n);
        n = prox;
    }
}

/* Procura e remove o nó com o ID numa lista. Saída: 1 se removeu. */
static int remove_da_lista(No **inicio, int id, Oferta *saida) {
    No *anterior = NULL;
    No *atual = *inicio;

    while (atual != NULL && atual->oferta.id != id) {
        anterior = atual;
        atual = atual->prox;
    }
    if (atual == NULL) {
        return 0;                       /* não está nesta lista */
    }
    if (anterior == NULL) {
        *inicio = atual->prox;          /* era o primeiro: o início muda */
    } else {
        anterior->prox = atual->prox;   /* "pula" o nó removido */
    }
    if (saida != NULL) {
        *saida = atual->oferta;
    }
    free(atual);
    return 1;
}

/* ---------- operações do TAD ---------- */

Mercado *mercado_cria(void) {
    Mercado *m = malloc(sizeof(Mercado));
    if (m == NULL) {
        return NULL;
    }
    m->compras = NULL;
    m->vendas = NULL;
    m->proximo_id = 1;   /* IDs começam em 1 para ficar natural na tela */
    return m;
}

void mercado_libera(Mercado *m) {
    if (m == NULL) {
        return;
    }
    mercado_limpa(m);
    free(m);
}

int mercado_adiciona(Mercado *m, int jogador, TipoOferta tipo, int preco) {
    No **inicio = inicio_da_lista(m, tipo);
    No *anterior = NULL;
    No *atual = *inicio;
    No *novo = malloc(sizeof(No));

    if (novo == NULL) {
        return -1;
    }
    novo->oferta.id = m->proximo_id++;
    novo->oferta.jogador = jogador;
    novo->oferta.tipo = tipo;
    novo->oferta.preco = preco;

    /* Anda pela lista até achar o primeiro nó que deve ficar DEPOIS do novo.
     * É a mesma ideia do Insertion Sort: achar a posição e encaixar. */
    while (atual != NULL && !vem_antes(&novo->oferta, atual)) {
        anterior = atual;
        atual = atual->prox;
    }

    /* Encaixa o novo entre "anterior" e "atual". */
    novo->prox = atual;
    if (anterior == NULL) {
        *inicio = novo;          /* entrou no começo da lista */
    } else {
        anterior->prox = novo;
    }
    return novo->oferta.id;
}

int mercado_busca(const Mercado *m, int id, Oferta *saida) {
    const No *listas[2];
    const No *n;
    int i;

    listas[0] = m->compras;
    listas[1] = m->vendas;
    for (i = 0; i < 2; i++) {
        for (n = listas[i]; n != NULL; n = n->prox) {   /* busca sequencial */
            if (n->oferta.id == id) {
                if (saida != NULL) {
                    *saida = n->oferta;
                }
                return 1;
            }
        }
    }
    return 0;
}

int mercado_remove(Mercado *m, int id, Oferta *saida) {
    if (remove_da_lista(&m->compras, id, saida)) {
        return 1;
    }
    return remove_da_lista(&m->vendas, id, saida);
}

int mercado_quantidade(const Mercado *m, TipoOferta tipo) {
    const No *n = (tipo == OFERTA_COMPRA) ? m->compras : m->vendas;
    int total = 0;
    for (; n != NULL; n = n->prox) {
        total++;
    }
    return total;
}

int mercado_lista(const Mercado *m, TipoOferta tipo, Oferta *vetor, int max) {
    const No *n = (tipo == OFERTA_COMPRA) ? m->compras : m->vendas;
    int total = 0;
    for (; n != NULL && total < max; n = n->prox) {
        vetor[total] = n->oferta;
        total++;
    }
    return total;
}

void mercado_limpa(Mercado *m) {
    libera_lista(m->compras);
    libera_lista(m->vendas);
    m->compras = NULL;
    m->vendas = NULL;
}
