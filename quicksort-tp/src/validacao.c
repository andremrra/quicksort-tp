#include "validacao.h"

bool ordenacao_valida(const int *ordenado, const int *original, long tamanho)
{
    unsigned long long soma_ordenado = 0, soma_original = 0;
    unsigned long long xor_ordenado = 0, xor_original = 0;

    for (long i = 0; i < tamanho; i++) {
        /* um elemento maior que o seguinte = fora de ordem */
        if (i > 0 && ordenado[i - 1] > ordenado[i]) {
            return false;
        }
        const unsigned long long a = (unsigned long long)(long long)ordenado[i];
        const unsigned long long b = (unsigned long long)(long long)original[i];
        soma_ordenado += a;
        soma_original += b;
        xor_ordenado ^= a;
        xor_original ^= b;
    }

    return soma_ordenado == soma_original && xor_ordenado == xor_original;
}
