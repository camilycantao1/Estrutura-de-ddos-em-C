
#include <stdio.h>
#include <stdlib.h>

typedef struct No {
    int chave;
    int valor;
    struct No *prev;    
    struct No *next;    
    struct No *hnext;   
} No;

typedef struct {
    int capacidade;     
    int tamanho;        
    int num_baldes;
    No **baldes;       
    No *cabeca;         
    No *cauda;         
} LRUCache;


static int mostrar_mensagens = 1;

//FUNCOES AUXILIARES*/


static int indice_balde(const LRUCache *cache, int chave)
{
    int resto = chave % cache->num_baldes;

    if (resto < 0)
        resto = resto + cache->num_baldes;
    return resto;
}


static No *buscar_no(const LRUCache *cache, int chave)
{
    No *atual = cache->baldes[indice_balde(cache, chave)];

    while (atual != NULL && atual->chave != chave)
        atual = atual->hnext;
    return atual;
}


static void remover_da_lista(LRUCache *cache, No *no)
{
    if (no->prev != NULL)
        no->prev->next = no->next;
    else
        cache->cabeca = no->next;

    if (no->next != NULL)
        no->next->prev = no->prev;
    else
        cache->cauda = no->prev;

    no->prev = NULL;
    no->next = NULL;
}


static void inserir_na_cabeca(LRUCache *cache, No *no)
{
    no->prev = NULL;
    no->next = cache->cabeca;

    if (cache->cabeca != NULL)
        cache->cabeca->prev = no;
    cache->cabeca = no;

    if (cache->cauda == NULL)   
        cache->cauda = no;
}


static void remover_da_hash(LRUCache *cache, No *no)
{
    No **ponto = &cache->baldes[indice_balde(cache, no->chave)];

    while (*ponto != no)
        ponto = &(*ponto)->hnext;
    *ponto = no->hnext;
}


static void despejar_cauda(LRUCache *cache)
{
    No *velho = cache->cauda;

    if (velho == NULL)
        return;

    if (mostrar_mensagens)
        printf("  [evicao] chave %d (valor %d) foi removida\n",
               velho->chave, velho->valor);
    remover_da_lista(cache, velho);
    remover_da_hash(cache, velho);
    free(velho);
    cache->tamanho--;
}


LRUCache *lru_create(int capacity)
{
    LRUCache *cache;
    int i;

    if (capacity <= 0)
        return NULL;

    cache = (LRUCache *) malloc(sizeof(LRUCache));
    if (cache == NULL)
        return NULL;

    cache->capacidade = capacity;
    cache->tamanho = 0;
    cache->cabeca = NULL;
    cache->cauda = NULL;
    cache->num_baldes = capacity;   

    cache->baldes = (No **) malloc(cache->num_baldes * sizeof(No *));
    if (cache->baldes == NULL) {
        free(cache);
        return NULL;
    }
    for (i = 0; i < cache->num_baldes; i++)
        cache->baldes[i] = NULL;

    return cache;
}


int lru_get(LRUCache *cache, int key)
{
    No *no;

    if (cache == NULL)
        return -1;

    no = buscar_no(cache, key);
    if (no == NULL)
        return -1;

    remover_da_lista(cache, no);
    inserir_na_cabeca(cache, no);
    return no->valor;
}


void lru_put(LRUCache *cache, int key, int value)
{
    No *no;
    int b;

    if (cache == NULL)
        return;

    no = buscar_no(cache, key);
    if (no != NULL) {
        no->valor = value;
        remover_da_lista(cache, no);
        inserir_na_cabeca(cache, no);
        return;
    }

    if (cache->tamanho == cache->capacidade)
        despejar_cauda(cache);

    no = (No *) malloc(sizeof(No));
    if (no == NULL) {
        printf("  Erro: sem memoria\n");
        return;
    }
    no->chave = key;
    no->valor = value;

    b = indice_balde(cache, key);
    no->hnext = cache->baldes[b];   
    cache->baldes[b] = no;

    inserir_na_cabeca(cache, no);
    cache->tamanho++;
}

void lru_free(LRUCache *cache)
{
    No *atual, *proximo;

    if (cache == NULL)
        return;

    atual = cache->cabeca;
    while (atual != NULL) {
        proximo = atual->next;
        free(atual);
        atual = proximo;
    }
    free(cache->baldes);
    free(cache);
}



void lru_print_cache(const LRUCache *cache)
{
    No *no;
    int i;

    if (cache == NULL) {
        printf("(cache inexistente)\n");
        return;
    }

    printf("\n=== CACHE LRU (%d/%d) ===\n", cache->tamanho, cache->capacidade);

    printf("Lista [cabeca = mais recente]: ");
    if (cache->cabeca == NULL)
        printf("(vazia)");
    for (no = cache->cabeca; no != NULL; no = no->next) {
        printf("(%d:%d)", no->chave, no->valor);
        if (no->next != NULL)
            printf(" <-> ");
    }
    printf("   [cauda = menos recente]\n");

    printf("Tabela hash:\n");
    for (i = 0; i < cache->num_baldes; i++) {
        printf("  balde %2d: ", i);
        if (cache->baldes[i] == NULL)
            printf("vazio");
        for (no = cache->baldes[i]; no != NULL; no = no->hnext) {
            printf("(%d:%d)", no->chave, no->valor);
            if (no->hnext != NULL)
                printf(" -> ");
        }
        printf("\n");
    }
}


#ifndef MODO_TESTE

int main(void)
{
    LRUCache *cache = lru_create(3);
    int r;

    printf("1) Cache de capacidade 3. put(1,100) put(2,200) put(3,300)\n");
    lru_put(cache, 1, 100);
    lru_put(cache, 2, 200);
    lru_put(cache, 3, 300);
    lru_print_cache(cache);

    printf("\n2) get(1) promove a chave 1 para a cabeca\n");
    r = lru_get(cache, 1);
    printf("  get(1) = %d\n", r);
    lru_print_cache(cache);

    printf("\n3) put(4,400) com cache cheia: sai a chave 2 (menos recente)\n");
    lru_put(cache, 4, 400);
    lru_print_cache(cache);

    printf("\n4) get(2) agora nao existe\n");
    r = lru_get(cache, 2);
    printf("  get(2) = %d\n", r);

    printf("\n5) put(1,111) atualiza o valor sem mudar o tamanho\n");
    lru_put(cache, 1, 111);
    printf("  get(1) = %d\n", lru_get(cache, 1));
    lru_print_cache(cache);

    lru_free(cache);
    return 0;
}

#endif
