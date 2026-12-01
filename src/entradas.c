#include "entradas.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define FAIXA_ALEATORIA      1000000000ULL /* aleatorio: valores em [0, 1 bilhao) */
#define VALORES_DISTINTOS    100ULL        /* repetidos: so 100 valores diferentes */

const char *nome_do_perfil(Perfil perfil)
{
    static const char *const nomes[QTD_PERFIS] = {
        "aleatorio", "ordenado", "inverso", "repetidos", "pior_caso"
    };
    return nomes[perfil];
}

/*
 * Gerador de numeros pseudoaleatorios (SplitMix64).
 * E pequeno e da o mesmo resultado em qualquer computador,
 * diferente do rand() que muda de plataforma para plataforma.
 */
static unsigned long long proximo_aleatorio(unsigned long long *estado)
{
    unsigned long long z = (*estado += 0x9E3779B97F4A7C15ULL);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
    return z ^ (z >> 31);
}

/* Valores aleatorios em [0, faixa). */
static void preencher_aleatorio(int *vetor, long tamanho, unsigned long long semente,
                                unsigned long long faixa)
{
    unsigned long long estado = semente;
    for (long i = 0; i < tamanho; i++) {
        vetor[i] = (int)(proximo_aleatorio(&estado) % faixa);
    }
}

/* 0, 1, 2, ... */
static void preencher_ordenado(int *vetor, long tamanho)
{
    for (long i = 0; i < tamanho; i++) {
        vetor[i] = (int)i;
    }
}

/* n, n-1, ..., 1 */
static void preencher_inverso(int *vetor, long tamanho)
{
    for (long i = 0; i < tamanho; i++) {
        vetor[i] = (int)(tamanho - i);
    }
}

static void trocar_posicoes(long *posicoes, long i, long j)
{
    const long auxiliar = posicoes[i];
    posicoes[i] = posicoes[j];
    posicoes[j] = auxiliar;
}

/*
 * Monta, em O(n), a entrada que leva o Quicksort tradicional ao pior caso
 * (pivo central + particionamento de Lomuto).
 *
 * Ideia: se o pivo de um subvetor e o seu MENOR elemento, nenhum elemento e
 * "menor que o pivo", o laco do Lomuto nao troca nada, e a particao fica
 * com tamanho-1 elementos do lado direito.
 *
 * Em vez de escolher os valores direto, acompanhamos as POSICOES originais.
 * Em cada passo, com valor = 1, 2, ..., n:
 *   - o pivo central vai para o fim (a mesma troca do algoritmo);
 *   - a posicao que esta no fim recebe o menor valor ainda nao usado;
 *   - aplicamos a troca final da particao (inicio <-> fim) e avancamos.
 */
static bool preencher_pior_caso(int *vetor, long tamanho)
{
    if (tamanho < 1) {
        return true;
    }

    long *posicoes = malloc((size_t)tamanho * sizeof *posicoes);
    if (posicoes == NULL) {
        return false;
    }
    for (long i = 0; i < tamanho; i++) {
        posicoes[i] = i;
    }

    const long fim = tamanho - 1;
    long inicio = 0;
    for (long valor = 1; valor <= tamanho; valor++, inicio++) {
        const long meio = inicio + (fim - inicio) / 2;
        trocar_posicoes(posicoes, meio, fim);
        vetor[posicoes[fim]] = (int)valor;
        trocar_posicoes(posicoes, inicio, fim);
    }

    free(posicoes);
    return true;
}

bool gerar_entrada(int *vetor, long tamanho, Perfil perfil, unsigned long long semente)
{
    switch (perfil) {
    case PERFIL_ALEATORIO:
        preencher_aleatorio(vetor, tamanho, semente, FAIXA_ALEATORIA);
        return true;
    case PERFIL_ORDENADO:
        preencher_ordenado(vetor, tamanho);
        return true;
    case PERFIL_INVERSO:
        preencher_inverso(vetor, tamanho);
        return true;
    case PERFIL_REPETIDOS:
        preencher_aleatorio(vetor, tamanho, semente, VALORES_DISTINTOS);
        return true;
    case PERFIL_PIOR_CASO:
        return preencher_pior_caso(vetor, tamanho);
    default:
        return false;
    }
}

bool ler_entrada_de_arquivo(const char *caminho, int **vetor, long *tamanho,
                            bool *tinha_cabecalho)
{
    FILE *arquivo = fopen(caminho, "r");
    if (arquivo == NULL) {
        return false;
    }

    long capacidade = 1024;
    long quantidade = 0;
    int *valores = malloc((size_t)capacidade * sizeof *valores);
    if (valores == NULL) {
        fclose(arquivo);
        return false;
    }

    /* le numero por numero, aumentando o vetor quando enche */
    int numero;
    while (fscanf(arquivo, "%d", &numero) == 1) {
        if (quantidade == capacidade) {
            capacidade *= 2;
            int *maior = realloc(valores, (size_t)capacidade * sizeof *valores);
            if (maior == NULL) {
                free(valores);
                fclose(arquivo);
                return false;
            }
            valores = maior;
        }
        valores[quantidade++] = numero;
    }

    const bool chegou_ao_fim = feof(arquivo) != 0;
    fclose(arquivo);

    if (!chegou_ao_fim) { /* parou em algo que nao e inteiro */
        free(valores);
        return false;
    }

    /* cabecalho "N": primeiro numero igual a quantidade dos que vem depois */
    *tinha_cabecalho = false;
    if (quantidade >= 2 && valores[0] == quantidade - 1) {
        memmove(valores, valores + 1, (size_t)(quantidade - 1) * sizeof *valores);
        quantidade--;
        *tinha_cabecalho = true;
    }

    *vetor = valores;
    *tamanho = quantidade;
    return true;
}
