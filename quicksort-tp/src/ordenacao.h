#ifndef ORDENACAO_H
#define ORDENACAO_H

#include "metricas.h"

/*
 * Assinatura comum das tres versoes (assim o experimento trata todas igual).
 * Todas ordenam vetor[0..tamanho-1] em ordem crescente.
 *
 *  - limiar:   o valor M do enunciado. Subvetores com MENOS de M elementos
 *              sao ordenados com Insertion Sort. A versao tradicional ignora.
 *  - metricas: contadores opcionais (pode ser NULL).
 */
typedef void (*FuncaoOrdenacao)(int *vetor, long tamanho, long limiar, Metricas *metricas);

/*
 * (a) Quicksort tradicional.
 *     Pivo: elemento CENTRAL do subvetor, indice inicio + (fim - inicio) / 2.
 *     Particionamento: Lomuto (o pivo e levado para a ultima posicao).
 */
void quicksort_tradicional(int *vetor, long tamanho, long limiar, Metricas *metricas);

/*
 * (b) Quicksort hibrido: mesma escolha de pivo de (a), mas subvetores com
 *     menos de `limiar` elementos usam Insertion Sort.
 */
void quicksort_hibrido(int *vetor, long tamanho, long limiar, Metricas *metricas);

/*
 * (c) Quicksort hibrido com mediana de tres: igual a (b), mas o pivo e a
 *     mediana entre o primeiro, o central e o ultimo elemento do subvetor.
 */
void quicksort_hibrido_mediana3(int *vetor, long tamanho, long limiar, Metricas *metricas);

#endif /* ORDENACAO_H */
