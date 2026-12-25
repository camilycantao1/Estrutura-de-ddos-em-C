/*
 * PROJETO 1: Comparacao entre Busca Linear e Busca Binaria
 *
 * Compilar:  gcc busca.c -o busca
 * Executar:  ./busca        (no Windows: busca.exe)
 */

#include <stdio.h>   
#include <stdlib.h>  
#include <time.h>   

#define REPETICOES   1000      
#define VALOR_MAXIMO 10000000 
#define CHAVE_AUSENTE -1       


int sortear_numero(void)
{
    int parte_alta  = rand() % 32768;
    int parte_baixa = rand() % 32768;

    return (parte_alta * 32768 + parte_baixa) % VALOR_MAXIMO;
}

int gerar_arquivo(const char *nome, int n)
{
    FILE *arquivo;
    int *dados;
    int i;

    if (n <= 0)
        return 0;

    dados = (int *) malloc(n * sizeof(int));
    if (dados == NULL)
        return 0;

    for (i = 0; i < n; i++)
        dados[i] = sortear_numero();

    arquivo = fopen(nome, "w");
    if (arquivo == NULL) {
        free(dados);
        return 0;
    }

    fprintf(arquivo, "%d\n", n);
    fprintf(arquivo, "%d %d %d\n", CHAVE_AUSENTE, dados[0], dados[n - 1]);

    for (i = 0; i < n; i++)
        fprintf(arquivo, "%d\n", dados[i]);

    fclose(arquivo);
    free(dados);
    return 1;
}

int *ler_arquivo(const char *nome, int *n, int chaves[3])
{
    FILE *arquivo;
    int *vetor;
    int i;

    arquivo = fopen(nome, "r");
    if (arquivo == NULL)
        return NULL;

    if (fscanf(arquivo, "%d", n) != 1 || *n <= 0 ||
        fscanf(arquivo, "%d %d %d", &chaves[0], &chaves[1], &chaves[2]) != 3) {
        fclose(arquivo);
        return NULL;
    }

    vetor = (int *) malloc((*n) * sizeof(int));
    if (vetor == NULL) {
        fclose(arquivo);
        return NULL;
    }

    for (i = 0; i < *n; i++) {
        if (fscanf(arquivo, "%d", &vetor[i]) != 1) {
            free(vetor);
            fclose(arquivo);
            return NULL;
        }
    }

    fclose(arquivo);
    return vetor;
}


int *copiar_vetor(const int *origem, int n)
{
    int i;
    int *copia = (int *) malloc(n * sizeof(int));

    if (copia == NULL)
        return NULL;

    for (i = 0; i < n; i++)
        copia[i] = origem[i];

    return copia;
}


void ordenar(int *v, int n)
{
    int salto, i, j, atual;

    for (salto = n / 2; salto > 0; salto = salto / 2) {
        for (i = salto; i < n; i++) {
            atual = v[i];
            j = i;

            while (j >= salto && v[j - salto] > atual) {
                v[j] = v[j - salto];
                j = j - salto;
            }
            v[j] = atual;
        }
    }
}


int busca_linear(const int *v, int n, int chave, int *comparacoes)
{
    int i;
    *comparacoes = 0;

    for (i = 0; i < n; i++) {
        (*comparacoes)++;
        if (v[i] == chave)
            return i;
    }
    return -1;
}


int busca_binaria(const int *v, int n, int chave, int *comparacoes)
{
    int inicio = 0;
    int fim = n - 1;
    int meio;
    *comparacoes = 0;

    while (inicio <= fim) {
        meio = inicio + (fim - inicio) / 2;
        (*comparacoes)++;   

        if (v[meio] == chave)
            return meio;

        if (chave < v[meio])
            fim = meio - 1;    
        else
            inicio = meio + 1;  
    }
    return -1;
}


double medir_linear(const int *v, int n, int chave, int *comparacoes)
{
    clock_t inicio, fim;
    long total = 0;
    int i;
    volatile int alvo = chave;   
    volatile int resultado;      

    inicio = clock();
    do {
        for (i = 0; i < REPETICOES; i++)
            resultado = busca_linear(v, n, alvo, comparacoes);
        total += REPETICOES;
        fim = clock();
    } while (fim - inicio < CLOCKS_PER_SEC / 10);

    (void) resultado;  

    return (double)(fim - inicio) / CLOCKS_PER_SEC * 1000000.0 / total;
}

double medir_binaria(const int *v, int n, int chave, int *comparacoes)
{
    clock_t inicio, fim;
    long total = 0;
    int i;
    volatile int alvo = chave;   
    volatile int resultado;      

    inicio = clock();
    do {
        for (i = 0; i < REPETICOES; i++)
            resultado = busca_binaria(v, n, alvo, comparacoes);
        total += REPETICOES;
        fim = clock();
    } while (fim - inicio < CLOCKS_PER_SEC / 10);

    (void) resultado;  /* o valor em si nao e usado */

    return (double)(fim - inicio) / CLOCKS_PER_SEC * 1000000.0 / total;
}

#ifndef MODO_TESTE

void imprimir_linha(void)
{
    printf("+---------+------------------+----------------+---------+----------------+---------+\n");
}

int main(void)
{
    int tamanhos[4] = {1000, 10000, 100000, 1000000};
    const char *arquivos[4] = {"dados_1000.txt", "dados_10000.txt",
                               "dados_100000.txt", "dados_1000000.txt"};
    const char *casos[3] = {"Ausente (pior)", "Primeiro", "Ultimo"};
    int t, c;

    srand((unsigned) time(NULL));  /* numeros diferentes a cada execucao */

    printf("\nCOMPARACAO: BUSCA LINEAR x BUSCA BINARIA\n");
    printf("Tempos medios em microssegundos (us). Comp. = comparacoes.\n");
    printf("A coluna Chave indica a posicao dela no arquivo original.\n\n");

    imprimir_linha();
    printf("| %-7s | %-16s | %-14s | %-7s | %-14s | %-7s |\n",
           "N", "Chave", "Linear (us)", "Comp.", "Binaria (us)", "Comp.");
    imprimir_linha();

    for (t = 0; t < 4; t++) {
        int n;
        int chaves[3];
        int *original;
        int *ordenado;

        if (!gerar_arquivo(arquivos[t], tamanhos[t])) {
            printf("Erro ao gerar o arquivo %s\n", arquivos[t]);
            return 1;
        }

        original = ler_arquivo(arquivos[t], &n, chaves);
        if (original == NULL) {
            printf("Erro ao ler o arquivo %s\n", arquivos[t]);
            return 1;
        }

        ordenado = copiar_vetor(original, n);
        if (ordenado == NULL) {
            printf("Memoria insuficiente\n");
            free(original);
            return 1;
        }
        ordenar(ordenado, n);  

        for (c = 0; c < 3; c++) {
            int comp_linear, comp_binaria;
            double tempo_linear, tempo_binaria;

            tempo_linear  = medir_linear(original, n, chaves[c], &comp_linear);
            tempo_binaria = medir_binaria(ordenado, n, chaves[c], &comp_binaria);

            printf("| %-7d | %-16s | %14.4f | %7d | %14.4f | %7d |\n",
                   n, casos[c], tempo_linear, comp_linear,
                   tempo_binaria, comp_binaria);
        }
        imprimir_linha();

        free(original);
        free(ordenado);
    }

    printf("\nLinear  O(N)    : N 10x maior -> cerca de 10x mais comparacoes no pior caso.\n");
    printf("Binaria O(log N): N 10x maior -> apenas 3 ou 4 comparacoes a mais.\n");

    return 0;
}



#endif
