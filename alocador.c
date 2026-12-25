//Projeto: alocador de memoria

#include <stdio.h>    

#define TAMANHO_HEAP 1024  
#define ALINHAMENTO  8    


typedef struct {
    size_t tamanho;   
    size_t livre;     
} Cabecalho;

static union {
    unsigned char bytes[TAMANHO_HEAP];
    double      alinha_double;
    long long   alinha_inteiro;
    void       *alinha_ponteiro;
} heap;

static int heap_iniciado = 0;


void heap_init(void)
{
    Cabecalho *primeiro = (Cabecalho *) heap.bytes;

    primeiro->tamanho = TAMANHO_HEAP - sizeof(Cabecalho);
    primeiro->livre = 1;
    heap_iniciado = 1;
}

Cabecalho *primeiro_bloco(void)
{
    if (!heap_iniciado)
        heap_init();

    return (Cabecalho *) heap.bytes;
}


void *area_de_dados(Cabecalho *bloco)
{
    
    return (void *) (bloco + 1);
}


Cabecalho *proximo_bloco(Cabecalho *bloco)
{
    
    unsigned char *endereco = (unsigned char *) area_de_dados(bloco);

    endereco = endereco + bloco->tamanho;

    if (endereco >= heap.bytes + TAMANHO_HEAP)
        return NULL;

    return (Cabecalho *) endereco;
}


size_t alinhar(size_t tamanho)
{
    size_t resto = tamanho % ALINHAMENTO;

    if (resto != 0)
        tamanho = tamanho + (ALINHAMENTO - resto);

    return tamanho;
}


static void dividir_bloco(Cabecalho *bloco, size_t tamanho)
{
    size_t sobra = bloco->tamanho - tamanho;
    Cabecalho *novo;

    
    if (sobra < sizeof(Cabecalho) + ALINHAMENTO)
        return;  

    novo = (Cabecalho *) ((unsigned char *) area_de_dados(bloco) + tamanho);
    novo->tamanho = sobra - sizeof(Cabecalho);
    novo->livre = 1;

    bloco->tamanho = tamanho;
}


static void fundir_com_proximo(Cabecalho *bloco)
{
    Cabecalho *vizinho = proximo_bloco(bloco);

    bloco->tamanho = bloco->tamanho + sizeof(Cabecalho) + vizinho->tamanho;
}

void *meu_malloc(size_t size)
{
    Cabecalho *atual;

    if (size == 0 || size > TAMANHO_HEAP)
        return NULL;

    size = alinhar(size);

    for (atual = primeiro_bloco(); atual != NULL; atual = proximo_bloco(atual)) {
        if (atual->livre && atual->tamanho >= size) {
            dividir_bloco(atual, size);
            atual->livre = 0;
            return area_de_dados(atual);
        }
    }

    return NULL;   
}


void meu_free(void *ptr)
{
    Cabecalho *anterior = NULL;
    Cabecalho *atual;
    Cabecalho *proximo;

    if (ptr == NULL)
        return;  
    atual = primeiro_bloco();
    while (atual != NULL && area_de_dados(atual) != ptr) {
        anterior = atual;
        atual = proximo_bloco(atual);
    }

    if (atual == NULL) {
        printf("Erro: ponteiro invalido em meu_free\n");
        return;
    }
    if (atual->livre) {
        printf("Erro: este bloco ja estava livre\n");
        return;
    }

    atual->livre = 1;

    
    proximo = proximo_bloco(atual);
    if (proximo != NULL && proximo->livre)
        fundir_com_proximo(atual);

   
    if (anterior != NULL && anterior->livre)
        fundir_com_proximo(anterior);
}

void heap_dump(void)
{
    Cabecalho *atual;
    int numero = 0;
    size_t usado = 0, livre = 0;
    size_t i, largura;

    printf("\nHEAP: %d bytes | cabecalho: %u bytes | inicio: %p\n",
           TAMANHO_HEAP, (unsigned) sizeof(Cabecalho), (void *) heap.bytes);

    
    for (atual = primeiro_bloco(); atual != NULL; atual = proximo_bloco(atual)) {
        largura = (sizeof(Cabecalho) + atual->tamanho) / 32;
        if (largura == 0)
            largura = 1;

        printf("|");
        for (i = 0; i < largura; i++)
            printf("%c", atual->livre ? '.' : '#');
    }
    printf("|\n");

    printf("+-------+--------------------+--------------------+-------+---------+\n");
    printf("| Bloco | End. do cabecalho  | End. dos dados     | Bytes | Estado  |\n");
    printf("+-------+--------------------+--------------------+-------+---------+\n");

    for (atual = primeiro_bloco(); atual != NULL; atual = proximo_bloco(atual)) {
        printf("| %5d | %18p | %18p | %5u | %-7s |\n",
               numero, (void *) atual, area_de_dados(atual),
               (unsigned) atual->tamanho,
               atual->livre ? "Livre" : "Ocupado");

        if (atual->livre)
            livre += atual->tamanho;
        else
            usado += atual->tamanho;
        numero++;
    }

    printf("+-------+--------------------+--------------------+-------+---------+\n");
    printf("Ocupado: %u | Livre: %u | Cabecalhos: %u\n",
           (unsigned) usado, (unsigned) livre,
           (unsigned) (numero * sizeof(Cabecalho)));
}


#ifndef MODO_TESTE

int main(void)
{
    void *a, *b, *c, *d;

    heap_init();
    printf("1) Heap vazio");
    heap_dump();

    a = meu_malloc(100);
    b = meu_malloc(200);
    c = meu_malloc(100);
    printf("\n2) Alocados A(100), B(200) e C(100)");
    heap_dump();

    meu_free(b);
    printf("\n3) B liberado (fragmentacao)");
    heap_dump();

    d = meu_malloc(80);
    printf("\n4) D(80) reaproveita o espaco de B (First-Fit)");
    heap_dump();

    meu_free(a);
    meu_free(d);
    printf("\n5) A e D liberados: viram um bloco so (coalescencia)");
    heap_dump();

    meu_free(c);
    printf("\n6) C liberado: heap volta a ser um unico bloco");
    heap_dump();

    printf("\n7) Pedido de 5000 bytes: %s\n",
           meu_malloc(5000) == NULL ? "NULL (sem memoria)" : "alocado");

    return 0;
}



#endif
