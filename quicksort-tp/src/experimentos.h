#ifndef EXPERIMENTOS_H
#define EXPERIMENTOS_H

#include "entradas.h"

#include <stdbool.h>
#include <stdio.h>

/* ---- Valores padrao (usados pelo menu e pela linha de comando) ------------ */

#define MAX_ITENS                16     /* maximo de tamanhos / candidatos de M */
#define PADRAO_REPETICOES        10
#define MIN_REPETICOES           5      /* minimo exigido no enunciado */
#define PADRAO_SEMENTE           42ULL
#define PADRAO_LIMIAR            20L    /* M usado quando nao ha calibracao */
#define TAMANHOS_PADRAO          { 1000, 5000, 10000, 50000 }
#define CANDIDATOS_PADRAO        { 5, 10, 20, 30, 50 }
#define ARQUIVO_BENCHMARK_PADRAO "benchmark.csv"
#define ARQUIVO_CALIBRACAO_PADRAO "calibracao.csv"

/* ---- Experimento principal: 5 perfis x tamanhos x 3 versoes --------------- */

typedef struct {
    const long *tamanhos;
    int qtd_tamanhos;
    int repeticoes;              /* repeticoes cronometradas por versao/entrada */
    long limiar;                 /* valor M usado pelas versoes (b) e (c)       */
    unsigned long long semente;
    FILE *csv;                   /* opcional (NULL = nao grava)                 */
} ConfigExperimento;

/* Devolve quantas ordenacoes sairam erradas (0 = tudo certo) ou -1 em erro. */
int executar_experimento(const ConfigExperimento *config);

/* ---- Calibracao de M ------------------------------------------------------
 * Mede o Quicksort hibrido (b) para cada candidato, em entradas de calibracao
 * (tamanhos e semente diferentes do experimento principal, sem o pior caso).
 * Cada caso e dividido pelo tempo do melhor M daquele caso; o M escolhido e o
 * de menor media dessas razoes.
 */
typedef struct {
    const long *candidatos;
    int qtd_candidatos;
    int repeticoes;
    unsigned long long semente;
    FILE *csv;                   /* opcional (NULL = nao grava) */
} ConfigCalibracao;

/* Devolve o M escolhido, ou 0 em caso de erro. */
long calibrar_limiar(const ConfigCalibracao *config);

/* ---- Modos auxiliares (menu e defesa pratica) ----------------------------- */

/* Compara as tres versoes em um unico perfil e tamanho. */
int comparar_perfil(long tamanho, Perfil perfil, long limiar, int repeticoes,
                    unsigned long long semente);

/* Compara as tres versoes em um vetor fornecido (ex.: massa do professor). */
int comparar_vetor(const int *vetor, long tamanho, long limiar, int repeticoes,
                   bool imprimir_ordenado);

/* Ordena um vetor pequeno com cada versao e mostra o resultado. */
void executar_demonstracao(unsigned long long semente);

#endif /* EXPERIMENTOS_H */
