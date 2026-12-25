# Estrutura de Dados em C

Cinco projetos em C que aplicam estruturas de dados e algoritmos a problemas práticos.

## Projetos

| Arquivo | O que faz | Conceitos |
|---|---|---|
| `algoritmo_de_busca.c` | Compara o tempo e o número de comparações das buscas linear e binária, de mil a um milhão de números | Busca linear, busca binária, Shell sort, arquivos |
| `alocador.c` | Simula `malloc` e `free` em um heap de 1024 bytes | First-Fit, divisão e fusão de blocos |
| `huffman.c` | Comprime e descomprime arquivos sem perda de dados | Árvore de Huffman, min-heap, manipulação de bits |
| `lru.c` | Cache que descarta o item usado há mais tempo | Tabela hash, lista duplamente encadeada |
| `roteador.c` | Encontra a rota de menor latência entre roteadores | Grafos, Dijkstra, min-heap |

## Como executar

É preciso ter o compilador GCC instalado. Exemplo com o cache LRU:

    gcc lru.c -o lru
    ./lru

No Windows, execute com `.\lru.exe`. Para os outros projetos, troque o nome do arquivo.

Sem argumentos, cada programa roda uma demonstração.

### Uso com seus próprios arquivos

Comprimir e descomprimir:

    ./huffman c entrada.txt saida.huff
    ./huffman d saida.huff restaurado.txt

Calcular uma rota (arquivo, origem e destino):

    ./roteador topologia.txt 1 6

O arquivo de topologia começa com o número de roteadores e de conexões. Cada linha seguinte tem origem, destino e latência.
