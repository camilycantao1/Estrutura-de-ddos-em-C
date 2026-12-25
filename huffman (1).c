

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define NUM_SIMBOLOS 256
#define MAX_CODIGO   257   


typedef struct No {
    unsigned char byte;
    unsigned long frequencia;
    struct No *esq;
    struct No *dir;
} No;

No *criar_no(unsigned char byte, unsigned long freq, No *esq, No *dir)
{
    No *no = (No *) malloc(sizeof(No));

    if (no == NULL)
        return NULL;
    no->byte = byte;
    no->frequencia = freq;
    no->esq = esq;
    no->dir = dir;
    return no;
}

void liberar_arvore(No *no)
{
    if (no == NULL)
        return;
    liberar_arvore(no->esq);
    liberar_arvore(no->dir);
    free(no);
}


typedef struct {
    No *itens[NUM_SIMBOLOS];
    int tamanho;
} MinHeap;

void heap_inserir(MinHeap *h, No *no)
{
    int i = h->tamanho;
    int pai;
    No *temp;

    h->itens[i] = no;
    h->tamanho++;

   
    while (i > 0) {
        pai = (i - 1) / 2;
        if (h->itens[pai]->frequencia <= h->itens[i]->frequencia)
            break;
        temp = h->itens[pai];
        h->itens[pai] = h->itens[i];
        h->itens[i] = temp;
        i = pai;
    }
}


No *heap_remover(MinHeap *h)
{
    No *menor = h->itens[0];
    int i = 0;
    int filho;
    No *temp;

    h->tamanho--;
    h->itens[0] = h->itens[h->tamanho];

    
    while (2 * i + 1 < h->tamanho) {
        filho = 2 * i + 1;
        if (filho + 1 < h->tamanho &&
            h->itens[filho + 1]->frequencia < h->itens[filho]->frequencia)
            filho++;
        if (h->itens[i]->frequencia <= h->itens[filho]->frequencia)
            break;
        temp = h->itens[i];
        h->itens[i] = h->itens[filho];
        h->itens[filho] = temp;
        i = filho;
    }
    return menor;
}


No *construir_arvore(const unsigned long freq[NUM_SIMBOLOS])
{
    MinHeap heap;
    No *a, *b, *pai;
    int i;

    heap.tamanho = 0;
    for (i = 0; i < NUM_SIMBOLOS; i++) {
        if (freq[i] > 0) {
            a = criar_no((unsigned char) i, freq[i], NULL, NULL);
            if (a == NULL)
                return NULL;   
            heap_inserir(&heap, a);
        }
    }

    if (heap.tamanho == 0)
        return NULL;

    
    while (heap.tamanho > 1) {
        a = heap_remover(&heap);
        b = heap_remover(&heap);
        pai = criar_no(0, a->frequencia + b->frequencia, a, b);
        if (pai == NULL)
            return NULL;
        heap_inserir(&heap, pai);
    }
    return heap_remover(&heap);
}


void gerar_codigos(const No *no, char *caminho, int fundo,
                   char codigos[NUM_SIMBOLOS][MAX_CODIGO])
{
    if (no->esq == NULL) {            
        if (fundo == 0) {           
            caminho[0] = '0';
            fundo = 1;
        }
        caminho[fundo] = '\0';
        strcpy(codigos[no->byte], caminho);
        return;
    }
    caminho[fundo] = '0';
    gerar_codigos(no->esq, caminho, fundo + 1, codigos);
    caminho[fundo] = '1';
    gerar_codigos(no->dir, caminho, fundo + 1, codigos);
}


void imprimir_arvore(const No *no, int nivel,
                     char codigos[NUM_SIMBOLOS][MAX_CODIGO])
{
    int i;

    if (no == NULL)
        return;

    for (i = 0; i < nivel; i++)
        printf("    ");

    if (no->esq == NULL) {
        if (no->byte >= 33 && no->byte <= 126)
            printf("Folha '%c'", no->byte);
        else
            printf("Folha 0x%02X", no->byte);
        printf(" freq=%lu codigo=%s\n", no->frequencia, codigos[no->byte]);
    } else {
        printf("No freq=%lu\n", no->frequencia);
    }
    imprimir_arvore(no->esq, nivel + 1, codigos);
    imprimir_arvore(no->dir, nivel + 1, codigos);
}


typedef struct {
    FILE *arquivo;
    unsigned char buffer;
    int usados;
} EscritorBits;

void escrever_bit(EscritorBits *e, int bit)
{
    e->buffer = (unsigned char) ((e->buffer << 1) | (bit & 1));
    e->usados++;

    if (e->usados == 8) {
        fputc(e->buffer, e->arquivo);
        e->buffer = 0;
        e->usados = 0;
    }
}

void descarregar_bits(EscritorBits *e)
{
    while (e->usados != 0)
        escrever_bit(e, 0);
}

typedef struct {
    FILE *arquivo;
    unsigned char buffer;
    int restantes;  
} LeitorBits;


int ler_bit(LeitorBits *l)
{
    int c;
    int bit;

    if (l->restantes == 0) {
        c = fgetc(l->arquivo);
        if (c == EOF)
            return -1;
        l->buffer = (unsigned char) c;
        l->restantes = 8;
    }
    l->restantes--;
    bit = (l->buffer >> l->restantes) & 1;
    return bit;
}

void escrever_inteiro(FILE *f, unsigned long valor, int n)
{
    int i;

    for (i = n - 1; i >= 0; i--)
        fputc((int) ((valor >> (8 * i)) & 0xFF), f);
}


int ler_inteiro(FILE *f, unsigned long *valor, int n)
{
    int i, c;

    *valor = 0;
    for (i = 0; i < n; i++) {
        c = fgetc(f);
        if (c == EOF)
            return 0;
        *valor = (*valor << 8) | (unsigned long) c;
    }
    return 1;
}


long tamanho_do_arquivo(const char *nome)
{
    FILE *f = fopen(nome, "rb");
    long tamanho;

    if (f == NULL)
        return -1;
    fseek(f, 0, SEEK_END);
    tamanho = ftell(f);
    fclose(f);
    return tamanho;
}


int comprimir(const char *entrada, const char *saida, int mostrar)
{
    static char codigos[NUM_SIMBOLOS][MAX_CODIGO];
    char caminho[MAX_CODIGO];
    unsigned long freq[NUM_SIMBOLOS];
    unsigned long total = 0;
    int diferentes = 0;
    FILE *in, *out;
    EscritorBits escritor;
    No *raiz;
    int c, i;
    long tam_original, tam_comprimido;

    in = fopen(entrada, "rb");
    if (in == NULL)
        return 0;

    
    for (i = 0; i < NUM_SIMBOLOS; i++) {
        freq[i] = 0;
        codigos[i][0] = '\0';
    }
    while ((c = fgetc(in)) != EOF) {
        freq[c]++;
        total++;
    }
    for (i = 0; i < NUM_SIMBOLOS; i++)
        if (freq[i] > 0)
            diferentes++;

    
    raiz = construir_arvore(freq);
    if (raiz != NULL)
        gerar_codigos(raiz, caminho, 0, codigos);

    
    out = fopen(saida, "wb");
    if (out == NULL) {
        fclose(in);
        liberar_arvore(raiz);
        return 0;
    }
    fputc('H', out);
    fputc('F', out);
    escrever_inteiro(out, (unsigned long) diferentes, 2);
    for (i = 0; i < NUM_SIMBOLOS; i++) {
        if (freq[i] > 0) {
            fputc(i, out);
            escrever_inteiro(out, freq[i], 4);
        }
    }

    
    rewind(in);
    escritor.arquivo = out;
    escritor.buffer = 0;
    escritor.usados = 0;
    while ((c = fgetc(in)) != EOF) {
        for (i = 0; codigos[c][i] != '\0'; i++)
            escrever_bit(&escritor, codigos[c][i] == '1');
    }
    descarregar_bits(&escritor);

    fclose(in);
    fclose(out);

    
    if (mostrar) {
        tam_original = (long) total;
        tam_comprimido = tamanho_do_arquivo(saida);

        printf("\n--- Arvore de Huffman ---\n");
        if (raiz == NULL)
            printf("(vazia: arquivo sem bytes)\n");
        else
            imprimir_arvore(raiz, 0, codigos);

        printf("\n--- Relatorio ---\n");
        printf("Tamanho original   : %ld bytes\n", tam_original);
        printf("Tamanho comprimido : %ld bytes (inclui cabecalho)\n",
               tam_comprimido);
        if (tam_original > 0)
            printf("Taxa de compressao : %.1f%% de reducao\n",
                   100.0 * (double) (tam_original - tam_comprimido) /
                   (double) tam_original);
        else
            printf("Taxa de compressao : nao se aplica (arquivo vazio)\n");
    }

    liberar_arvore(raiz);
    return 1;
}


int descomprimir(const char *entrada, const char *saida)
{
    unsigned long freq[NUM_SIMBOLOS];
    unsigned long total = 0, quantos, valor, i;
    FILE *in, *out;
    LeitorBits leitor;
    No *raiz, *no;
    int c1, c2, bit, c, k;

    in = fopen(entrada, "rb");
    if (in == NULL)
        return 0;

    c1 = fgetc(in);
    c2 = fgetc(in);
    if (c1 != 'H' || c2 != 'F' || !ler_inteiro(in, &quantos, 2) ||
        quantos > NUM_SIMBOLOS) {
        fclose(in);
        return 0;
    }
    for (k = 0; k < NUM_SIMBOLOS; k++)
        freq[k] = 0;
    for (i = 0; i < quantos; i++) {
        c = fgetc(in);
        if (c == EOF || !ler_inteiro(in, &valor, 4) || valor == 0 ||
            freq[c] != 0) {
            fclose(in);
            return 0;
        }
        freq[c] = valor;
        total += valor;
    }

    raiz = construir_arvore(freq);

    out = fopen(saida, "wb");
    if (out == NULL) {
        fclose(in);
        liberar_arvore(raiz);
        return 0;
    }

    leitor.arquivo = in;
    leitor.buffer = 0;
    leitor.restantes = 0;
    for (i = 0; i < total; i++) {
        no = raiz;
        if (no->esq == NULL) {
            if (ler_bit(&leitor) < 0)
                goto erro;
        }
        while (no->esq != NULL) {
            bit = ler_bit(&leitor);
            if (bit < 0)
                goto erro;  
            no = bit ? no->dir : no->esq;
        }
        fputc(no->byte, out);
    }

    fclose(in);
    fclose(out);
    liberar_arvore(raiz);
    return 1;

erro:
    fclose(in);
    fclose(out);
    liberar_arvore(raiz);
    return 0;
}


#ifndef MODO_TESTE

int arquivos_iguais(const char *a, const char *b)
{
    FILE *fa = fopen(a, "rb");
    FILE *fb = fopen(b, "rb");
    int ca, cb, iguais = 1;

    if (fa == NULL || fb == NULL) {
        if (fa != NULL) fclose(fa);
        if (fb != NULL) fclose(fb);
        return 0;
    }
    do {
        ca = fgetc(fa);
        cb = fgetc(fb);
        if (ca != cb)
            iguais = 0;
    } while (ca != EOF && cb != EOF && iguais);

    fclose(fa);
    fclose(fb);
    return iguais;
}

int main(int argc, char *argv[])
{
    FILE *f;
    int i;

    if (argc == 4 && argv[1][0] == 'c') {
        if (!comprimir(argv[2], argv[3], 1)) {
            printf("Erro ao comprimir\n");
            return 1;
        }
        printf("Arquivo gerado: %s\n", argv[3]);
        return 0;
    }
    if (argc == 4 && argv[1][0] == 'd') {
        if (!descomprimir(argv[2], argv[3])) {
            printf("Erro: arquivo invalido ou corrompido\n");
            return 1;
        }
        printf("Arquivo restaurado: %s\n", argv[3]);
        return 0;
    }
    if (argc != 1) {
        printf("Uso: %s c entrada saida.huff | %s d entrada.huff saida\n",
               argv[0], argv[0]);
        return 1;
    }

    f = fopen("exemplo.txt", "wb");
    if (f == NULL)
        return 1;
    for (i = 0; i < 5; i++)
        fputs("ABRACADABRA ", f);
    fclose(f);

    printf("Comprimindo exemplo.txt...\n");
    if (!comprimir("exemplo.txt", "exemplo.huff", 1))
        return 1;
    if (!descomprimir("exemplo.huff", "exemplo_restaurado.txt"))
        return 1;
    printf("\nRestaurado identico ao original? %s\n",
           arquivos_iguais("exemplo.txt", "exemplo_restaurado.txt") ? "SIM" : "NAO");
    return 0;
}


#endif
