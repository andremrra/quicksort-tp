#ifndef VALIDACAO_H
#define VALIDACAO_H

#include <stdbool.h>

/*
 * Confere automaticamente uma ordenacao:
 *   1. `ordenado` esta em ordem crescente;
 *   2. `ordenado` tem os mesmos elementos de `original` (mesma soma e mesmo
 *      XOR), o que detecta elementos perdidos ou repetidos por engano.
 */
bool ordenacao_valida(const int *ordenado, const int *original, long tamanho);

#endif /* VALIDACAO_H */
