

#include <stdio.h>
#include <stdlib.h>

#define INFINITO     2000000000   
#define MAX_CUSTO    100000       
#define MAX_VERTICES 10000



typedef struct Aresta {
    int destino;            
    int custo;
    struct Aresta *prox;
} Aresta;

typedef struct {
    int n;                            
    int entradas;           
    Aresta **listas;        
} Grafo;

Grafo *criar_grafo(int n)
{
    Grafo *g;
    int i;

    if (n <= 0 || n > MAX_VERTICES)
        return NULL;

    g = (Grafo *) malloc(sizeof(Grafo));
    if (g == NULL)
        return NULL;

    g->listas = (Aresta **) malloc(n * sizeof(Aresta *));
    if (g->listas == NULL) {
        free(g);
        return NULL;
    }
    g->n = n;
    g->entradas = 0;
    for (i = 0; i < n; i++)
        g->listas[i] = NULL;
    return g;
}


static int inserir_na_lista(Grafo *g, int origem, int destino, int custo)
{
    Aresta *nova = (Aresta *) malloc(sizeof(Aresta));

    if (nova == NULL)
        return 0;
    nova->destino = destino;
    nova->custo = custo;
    nova->prox = g->listas[origem];
    g->listas[origem] = nova;
    g->entradas++;
    return 1;
}


int adicionar_conexao(Grafo *g, int origem, int destino, int custo)
{
    if (g == NULL || origem < 0 || origem >= g->n ||
        destino < 0 || destino >= g->n ||
        custo < 0 || custo > MAX_CUSTO)
        return 0;

    if (!inserir_na_lista(g, origem, destino, custo))
        return 0;
    if (origem != destino)   /* laco: uma entrada basta */
        if (!inserir_na_lista(g, destino, origem, custo))
            return 0;
    return 1;
}

void liberar_grafo(Grafo *g)
{
    Aresta *atual, *proxima;
    int i;

    if (g == NULL)
        return;
    for (i = 0; i < g->n; i++) {
        atual = g->listas[i];
        while (atual != NULL) {
            proxima = atual->prox;
            free(atual);
            atual = proxima;
        }
    }
    free(g->listas);
    free(g);
}


Grafo *carregar_topologia(const char *nome)
{
    FILE *arquivo = fopen(nome, "r");
    Grafo *g;
    int n, m, i, origem, destino, custo;

    if (arquivo == NULL)
        return NULL;

    if (fscanf(arquivo, "%d %d", &n, &m) != 2 || m < 0) {
        fclose(arquivo);
        return NULL;
    }
    g = criar_grafo(n);
    if (g == NULL) {
        fclose(arquivo);
        return NULL;
    }

    for (i = 0; i < m; i++) {
        if (fscanf(arquivo, "%d %d %d", &origem, &destino, &custo) != 3 ||
            !adicionar_conexao(g, origem - 1, destino - 1, custo)) {
            liberar_grafo(g);   /* linha faltando ou invalida */
            fclose(arquivo);
            return NULL;
        }
    }
    fclose(arquivo);
    return g;
}



typedef struct {
    int vertice;
    int distancia;   
} ItemHeap;

typedef struct {
    ItemHeap *itens;
    int tamanho;
    int capacidade;
} MinHeap;

MinHeap *heap_criar(int capacidade)
{
    MinHeap *h = (MinHeap *) malloc(sizeof(MinHeap));

    if (h == NULL)
        return NULL;
    h->itens = (ItemHeap *) malloc(capacidade * sizeof(ItemHeap));
    if (h->itens == NULL) {
        free(h);
        return NULL;
    }
    h->tamanho = 0;
    h->capacidade = capacidade;
    return h;
}

void heap_liberar(MinHeap *h)
{
    if (h == NULL)
        return;
    free(h->itens);
    free(h);
}

int heap_vazia(const MinHeap *h)
{
    return h->tamanho == 0;
}


int heap_inserir(MinHeap *h, int vertice, int distancia)
{
    int i, pai;
    ItemHeap temp;

    if (h->tamanho == h->capacidade)
        return 0;

    i = h->tamanho;
    h->itens[i].vertice = vertice;
    h->itens[i].distancia = distancia;
    h->tamanho++;

    while (i > 0) {
        pai = (i - 1) / 2;
        if (h->itens[pai].distancia <= h->itens[i].distancia)
            break;
        temp = h->itens[pai];
        h->itens[pai] = h->itens[i];
        h->itens[i] = temp;
        i = pai;
    }
    return 1;
}

ItemHeap heap_extrair_min(MinHeap *h)
{
    ItemHeap menor = h->itens[0];
    ItemHeap temp;
    int i = 0, filho;

    h->tamanho--;
    h->itens[0] = h->itens[h->tamanho];

    
    while (2 * i + 1 < h->tamanho) {
        filho = 2 * i + 1;
        if (filho + 1 < h->tamanho &&
            h->itens[filho + 1].distancia < h->itens[filho].distancia)
            filho++;
        if (h->itens[i].distancia <= h->itens[filho].distancia)
            break;
        temp = h->itens[i];
        h->itens[i] = h->itens[filho];
        h->itens[filho] = temp;
        i = filho;
    }
    return menor;
}


int dijkstra(const Grafo *g, int origem, int dist[], int pred[])
{
    MinHeap *heap;
    ItemHeap item;
    Aresta *a;
    int i, u, novo;

    if (g == NULL || origem < 0 || origem >= g->n)
        return 0;

    for (i = 0; i < g->n; i++) {
        dist[i] = INFINITO;
        pred[i] = -1;
    }
    dist[origem] = 0;

   
    heap = heap_criar(g->entradas + 1);
    if (heap == NULL)
        return 0;
    heap_inserir(heap, origem, 0);

    while (!heap_vazia(heap)) {
        item = heap_extrair_min(heap);
        u = item.vertice;

        if (item.distancia > dist[u])
            continue;   

        for (a = g->listas[u]; a != NULL; a = a->prox) {
            novo = dist[u] + a->custo;   /* relaxamento */
            if (novo < dist[a->destino]) {
                dist[a->destino] = novo;
                pred[a->destino] = u;
                heap_inserir(heap, a->destino, novo);
            }
        }
    }
    heap_liberar(heap);
    return 1;
}


int obter_rota(const int pred[], const int dist[], int origem, int destino,
               int rota[])
{
    int quantidade = 0;
    int atual = destino;
    int i, temp;

    if (dist[destino] == INFINITO)
        return 0;

    while (atual != -1) {
        rota[quantidade] = atual;
        quantidade++;
        if (atual == origem)
            break;
        atual = pred[atual];
    }

    for (i = 0; i < quantidade / 2; i++) { 
        temp = rota[i];
        rota[i] = rota[quantidade - 1 - i];
        rota[quantidade - 1 - i] = temp;
    }
    return quantidade;
}



void imprimir_topologia(const Grafo *g)
{
    Aresta *a;
    int u;

    printf("\n=== TOPOLOGIA DA REDE: %d roteadores ===\n", g->n);

    printf("\nConexoes (latencia entre parenteses):\n");
    for (u = 0; u < g->n; u++)
        for (a = g->listas[u]; a != NULL; a = a->prox)
            if (u <= a->destino)
                printf("  [R%d] <--(%d)--> [R%d]\n", u + 1, a->custo,
                       a->destino + 1);

    printf("\nVizinhos de cada roteador:\n");
    for (u = 0; u < g->n; u++) {
        printf("  R%-3d: ", u + 1);
        if (g->listas[u] == NULL)
            printf("(isolado)");
        for (a = g->listas[u]; a != NULL; a = a->prox)
            printf("R%d(%d) ", a->destino + 1, a->custo);
        printf("\n");
    }
}


void imprimir_rota(const Grafo *g, int origem, int destino,
                   const int dist[], const int pred[])
{
    int *rota = (int *) malloc(g->n * sizeof(int));
    int quantidade, i, custo_salto;

    printf("\n=== ROTA DE R%d ATE R%d ===\n", origem + 1, destino + 1);
    if (rota == NULL) {
        printf("Erro: sem memoria\n");
        return;
    }

    quantidade = obter_rota(pred, dist, origem, destino, rota);
    if (quantidade == 0) {
        printf("Destino inalcancavel: nao existe caminho entre R%d e R%d.\n",
               origem + 1, destino + 1);
        free(rota);
        return;
    }

    printf("Rota: ");
    for (i = 0; i < quantidade; i++) {
        printf("R%d", rota[i] + 1);
        if (i < quantidade - 1)
            printf(" -> ");
    }
    printf("\n");

    for (i = 0; i + 1 < quantidade; i++) {
        
        custo_salto = dist[rota[i + 1]] - dist[rota[i]];
        printf("  Salto %d: R%d -> R%d  (latencia %d, acumulado %d)\n",
               i + 1, rota[i] + 1, rota[i + 1] + 1, custo_salto,
               dist[rota[i + 1]]);
    }
    printf("Custo total da latencia: %d\n", dist[destino]);
    free(rota);
}



#ifndef MODO_TESTE

int rotear(const Grafo *g, int origem, int destino)
{
    int *dist = (int *) malloc(g->n * sizeof(int));
    int *pred = (int *) malloc(g->n * sizeof(int));
    int ok = 0;

    if (dist != NULL && pred != NULL && dijkstra(g, origem, dist, pred)) {
        imprimir_rota(g, origem, destino, dist, pred);
        ok = 1;
    }
    free(dist);
    free(pred);
    return ok;
}

int main(int argc, char *argv[])
{
    Grafo *g;
    int origem, destino;
    FILE *f;

    if (argc == 4) {
        g = carregar_topologia(argv[1]);
        if (g == NULL) {
            printf("Erro: nao foi possivel ler a topologia '%s'\n", argv[1]);
            return 1;
        }
        origem = atoi(argv[2]);
        destino = atoi(argv[3]);
        if (origem < 1 || origem > g->n || destino < 1 || destino > g->n) {
            printf("Erro: origem e destino devem estar entre 1 e %d\n", g->n);
            liberar_grafo(g);
            return 1;
        }
        imprimir_topologia(g);
        rotear(g, origem - 1, destino - 1);
        liberar_grafo(g);
        return 0;
    }
    if (argc != 1) {
        printf("Uso: %s topologia.txt ORIGEM DESTINO\n", argv[0]);
        return 1;
    }

    
    f = fopen("topologia_exemplo.txt", "w");
    if (f == NULL)
        return 1;
    fprintf(f, "6 8\n1 2 7\n1 3 2\n3 2 3\n2 4 5\n3 4 10\n3 5 4\n5 4 2\n5 6 6\n");
    fclose(f);

    g = carregar_topologia("topologia_exemplo.txt");
    if (g == NULL)
        return 1;
    imprimir_topologia(g);
    printf("\nA conexao direta R1-R2 custa 7, mas existe R1 -> R3 -> R2 por 5.\n");
    rotear(g, 0, 5);
    rotear(g, 0, 1);
    liberar_grafo(g);
    return 0;
}


#endif
