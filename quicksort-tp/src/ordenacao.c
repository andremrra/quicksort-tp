#include "ordenacao.h"

/*
 * As tres versoes usam o mesmo codigo. O que muda e so a configuracao:
 *
 *   versao                         limiar   pivo
 *   (a) tradicional                0        central
 *   (b) hibrido                    M        central
 *   (c) hibrido + mediana de tres  M        mediana(primeiro, central, ultimo)
 *
 * Com limiar = 0 o Insertion Sort nunca e usado: sobra o Quicksort puro.
 */

typedef enum {
    PIVO_CENTRAL,
    PIVO_MEDIANA_DE_TRES
} PoliticaPivo;

/* Agrupa os dados que a recursao precisa carregar. */
typedef struct {
    int *vetor;
    long limiar;
    PoliticaPivo politica;
    Metricas *metricas;
} Contexto;

/* Troca dois elementos (uma troca = 2 movimentacoes). */
static void trocar(int *vetor, long i, long j, Metricas *metricas)
{
    if (i == j) {
        return;
    }
    const int auxiliar = vetor[i];
    vetor[i] = vetor[j];
    vetor[j] = auxiliar;
    contar_movimentacoes(metricas, 2);
}

/* Insertion Sort em vetor[inicio..fim]. */
static void insertion_sort(int *vetor, long inicio, long fim, Metricas *metricas)
{
    for (long i = inicio + 1; i <= fim; i++) {
        const int chave = vetor[i];   /* elemento que vamos encaixar */
        long j = i - 1;

        /* desloca para a direita os elementos maiores que a chave */
        while (j >= inicio) {
            contar_comparacao(metricas);
            if (vetor[j] <= chave) {
                break;
            }
            vetor[j + 1] = vetor[j];
            contar_movimentacoes(metricas, 1);
            j--;
        }

        /* coloca a chave no buraco aberto (se ela saiu do lugar) */
        if (j + 1 != i) {
            vetor[j + 1] = chave;
            contar_movimentacoes(metricas, 1);
        }
    }
}

/* Devolve o indice (inicio, meio ou fim) do elemento que e a mediana dos tres. */
static long indice_da_mediana(const int *vetor, long inicio, long meio, long fim,
                              Metricas *metricas)
{
    const int primeiro = vetor[inicio];
    const int central = vetor[meio];
    const int ultimo = vetor[fim];

    contar_comparacao(metricas);
    if (primeiro < central) {
        contar_comparacao(metricas);
        if (central < ultimo) {
            return meio;                        /* primeiro < central < ultimo */
        }
        contar_comparacao(metricas);
        return (primeiro < ultimo) ? fim : inicio;
    }

    contar_comparacao(metricas);
    if (primeiro < ultimo) {
        return inicio;                          /* central <= primeiro < ultimo */
    }
    contar_comparacao(metricas);
    return (central < ultimo) ? fim : meio;
}

/* Escolhe o indice do pivo conforme a politica da versao. */
static long escolher_pivo(const Contexto *contexto, long inicio, long fim)
{
    const long meio = inicio + (fim - inicio) / 2;

    if (contexto->politica == PIVO_MEDIANA_DE_TRES) {
        return indice_da_mediana(contexto->vetor, inicio, meio, fim, contexto->metricas);
    }
    return meio;
}

/*
 * Particionamento de Lomuto em vetor[inicio..fim]:
 *  1. leva o pivo escolhido para a ultima posicao;
 *  2. manda para o comeco os elementos MENORES que o pivo;
 *  3. coloca o pivo na posicao final e devolve essa posicao.
 * No fim: [inicio..p-1] < pivo <= [p+1..fim].
 */
static long particionar(const Contexto *contexto, long inicio, long fim)
{
    int *vetor = contexto->vetor;
    Metricas *metricas = contexto->metricas;

    trocar(vetor, escolher_pivo(contexto, inicio, fim), fim, metricas);
    const int pivo = vetor[fim];

    long fronteira = inicio;   /* tudo antes da fronteira e menor que o pivo */
    for (long j = inicio; j < fim; j++) {
        contar_comparacao(metricas);
        if (vetor[j] < pivo) {
            trocar(vetor, fronteira, j, metricas);
            fronteira++;
        }
    }

    trocar(vetor, fronteira, fim, metricas);
    return fronteira;
}

/* Parte recursiva: ordena vetor[inicio..fim]. */
static void quicksort_recursivo(const Contexto *contexto, long inicio, long fim,
                                long profundidade)
{
    registrar_profundidade(contexto->metricas, profundidade);

    /* caso base: 0 ou 1 elemento ja esta ordenado */
    if (inicio >= fim) {
        return;
    }

    /* subvetor pequeno: usa Insertion Sort (so nas versoes hibridas) */
    if (fim - inicio + 1 < contexto->limiar) {
        insertion_sort(contexto->vetor, inicio, fim, contexto->metricas);
        return;
    }

    const long posicao_pivo = particionar(contexto, inicio, fim);
    quicksort_recursivo(contexto, inicio, posicao_pivo - 1, profundidade + 1);
    quicksort_recursivo(contexto, posicao_pivo + 1, fim, profundidade + 1);
}

static void executar_quicksort(int *vetor, long tamanho, long limiar,
                               PoliticaPivo politica, Metricas *metricas)
{
    if (tamanho < 2) {
        return;
    }
    const Contexto contexto = { vetor, limiar, politica, metricas };
    quicksort_recursivo(&contexto, 0, tamanho - 1, 1);
}

void quicksort_tradicional(int *vetor, long tamanho, long limiar, Metricas *metricas)
{
    (void)limiar; /* o tradicional nao usa Insertion Sort */
    executar_quicksort(vetor, tamanho, 0, PIVO_CENTRAL, metricas);
}

void quicksort_hibrido(int *vetor, long tamanho, long limiar, Metricas *metricas)
{
    executar_quicksort(vetor, tamanho, limiar, PIVO_CENTRAL, metricas);
}

void quicksort_hibrido_mediana3(int *vetor, long tamanho, long limiar, Metricas *metricas)
{
    executar_quicksort(vetor, tamanho, limiar, PIVO_MEDIANA_DE_TRES, metricas);
}
