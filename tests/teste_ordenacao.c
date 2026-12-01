/*
 * Testes de correcao das tres versoes, do gerador de pior caso e do validador.
 * Compilar e rodar: mingw32-make teste
 */
#include "entradas.h"
#include "ordenacao.h"
#include "validacao.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int falhas = 0;

/* Se a condicao for falsa, conta uma falha e mostra a mensagem. */
#define VERIFICAR(condicao, ...)                                      \
    do {                                                              \
        if (!(condicao)) {                                            \
            falhas++;                                                 \
            printf("FALHA %s:%d: ", __FILE__, __LINE__);              \
            printf(__VA_ARGS__);                                      \
            printf("\n");                                             \
        }                                                             \
    } while (0)

typedef struct {
    const char *nome;
    FuncaoOrdenacao ordenar;
} Algoritmo;

static const Algoritmo ALGORITMOS[] = {
    { "tradicional",      quicksort_tradicional },
    { "hibrido",          quicksort_hibrido },
    { "hibrido_mediana3", quicksort_hibrido_mediana3 },
};
#define QTD_ALGORITMOS ((int)(sizeof ALGORITMOS / sizeof ALGORITMOS[0]))

/* Valores de M testados (inclui valores maiores que o vetor). */
static const long LIMIARES[] = { 2, 3, 5, 20, 1000 };
#define QTD_LIMIARES ((int)(sizeof LIMIARES / sizeof LIMIARES[0]))

/* Ordena uma copia do vetor original e confere o resultado. */
static void conferir_ordenacao(const Algoritmo *algoritmo, const int *original, long tamanho,
                               long limiar, const char *descricao)
{
    int *trabalho = malloc((size_t)(tamanho > 0 ? tamanho : 1) * sizeof *trabalho);
    if (trabalho == NULL) {
        falhas++;
        printf("FALHA: sem memoria\n");
        return;
    }
    memcpy(trabalho, original, (size_t)tamanho * sizeof *trabalho);
    algoritmo->ordenar(trabalho, tamanho, limiar, NULL);
    VERIFICAR(ordenacao_valida(trabalho, original, tamanho),
              "%s, M=%ld, n=%ld, %s: ordenacao invalida", algoritmo->nome, limiar, tamanho,
              descricao);
    free(trabalho);
}

/* Testa TODAS as permutacoes de 0..tam-1, para tam de 1 a 7 (algoritmo de Heap). */
static void testar_todas_as_permutacoes(void)
{
    enum { TAM_MAX = 7 };

    for (int a = 0; a < QTD_ALGORITMOS; a++) {
        for (int l = 0; l < QTD_LIMIARES; l++) {
            for (int tam = 1; tam <= TAM_MAX; tam++) {
                int permutacao[TAM_MAX];
                int contadores[TAM_MAX] = { 0 };
                for (int i = 0; i < tam; i++) {
                    permutacao[i] = i;
                }
                conferir_ordenacao(&ALGORITMOS[a], permutacao, tam, LIMIARES[l], "permutacao");

                int i = 0;
                while (i < tam) {
                    if (contadores[i] < i) {
                        const int j = (i % 2 == 0) ? 0 : contadores[i];
                        const int auxiliar = permutacao[j];
                        permutacao[j] = permutacao[i];
                        permutacao[i] = auxiliar;
                        conferir_ordenacao(&ALGORITMOS[a], permutacao, tam, LIMIARES[l],
                                           "permutacao");
                        contadores[i]++;
                        i = 0;
                    } else {
                        contadores[i] = 0;
                        i++;
                    }
                }
            }
        }
    }
}

/* Os cinco perfis, em varios tamanhos (inclui 0, 1 e 2 elementos). */
static void testar_perfis(void)
{
    static const long tamanhos[] = { 0, 1, 2, 3, 10, 100, 1000, 5000 };

    for (int p = 0; p < QTD_PERFIS; p++) {
        for (size_t t = 0; t < sizeof tamanhos / sizeof tamanhos[0]; t++) {
            const long tamanho = tamanhos[t];
            int *vetor = malloc((size_t)(tamanho > 0 ? tamanho : 1) * sizeof *vetor);
            VERIFICAR(vetor != NULL, "sem memoria");
            if (vetor == NULL) {
                return;
            }
            VERIFICAR(gerar_entrada(vetor, tamanho, (Perfil)p, 123), "geracao falhou");

            for (int a = 0; a < QTD_ALGORITMOS; a++) {
                for (int l = 0; l < QTD_LIMIARES; l++) {
                    conferir_ordenacao(&ALGORITMOS[a], vetor, tamanho, LIMIARES[l],
                                       nome_do_perfil((Perfil)p));
                }
            }
            free(vetor);
        }
    }
}

static void testar_iguais_e_negativos(void)
{
    int iguais[50];
    int misturado[] = { 5, -3, 0, -3, 99, -100, 7, 7, 0, 1 };

    for (int i = 0; i < 50; i++) {
        iguais[i] = 4;
    }
    for (int a = 0; a < QTD_ALGORITMOS; a++) {
        for (int l = 0; l < QTD_LIMIARES; l++) {
            conferir_ordenacao(&ALGORITMOS[a], iguais, 50, LIMIARES[l], "todos iguais");
            conferir_ordenacao(&ALGORITMOS[a], misturado, 10, LIMIARES[l],
                               "negativos e repetidos");
        }
    }
}

/*
 * No pior caso montado, TODA particao do tradicional deixa uma parte vazia:
 *   comparacoes = (n-1) + (n-2) + ... + 1 = n(n-1)/2   e   profundidade = n.
 */
static void testar_pior_caso_quadratico(void)
{
    static const long tamanhos[] = { 2, 3, 10, 101, 1000, 4000 };

    for (size_t t = 0; t < sizeof tamanhos / sizeof tamanhos[0]; t++) {
        const long n = tamanhos[t];
        int *vetor = malloc((size_t)n * sizeof *vetor);
        VERIFICAR(vetor != NULL, "sem memoria");
        if (vetor == NULL) {
            return;
        }
        gerar_entrada(vetor, n, PERFIL_PIOR_CASO, 0);

        Metricas metricas;
        metricas_zerar(&metricas);
        quicksort_tradicional(vetor, n, 0, &metricas);

        VERIFICAR(metricas.comparacoes == (unsigned long long)n * (unsigned long long)(n - 1) / 2,
                  "pior caso n=%ld: %llu comparacoes (esperado n(n-1)/2)", n,
                  metricas.comparacoes);
        VERIFICAR(metricas.profundidade_max == n,
                  "pior caso n=%ld: profundidade %ld (esperada %ld)", n,
                  metricas.profundidade_max, n);
        free(vetor);
    }
}

static void testar_validador(void)
{
    const int original[] = { 3, 1, 2 };
    const int certo[] = { 1, 2, 3 };
    const int desordenado[] = { 1, 3, 2 };
    const int elemento_trocado[] = { 1, 2, 2 };

    VERIFICAR(ordenacao_valida(certo, original, 3), "validador rejeitou vetor correto");
    VERIFICAR(!ordenacao_valida(desordenado, original, 3), "validador aceitou vetor desordenado");
    VERIFICAR(!ordenacao_valida(elemento_trocado, original, 3),
              "validador aceitou elemento trocado");
}

int main(void)
{
    testar_validador();
    testar_todas_as_permutacoes();
    testar_perfis();
    testar_iguais_e_negativos();
    testar_pior_caso_quadratico();

    if (falhas == 0) {
        printf("Todos os testes passaram.\n");
        return EXIT_SUCCESS;
    }
    printf("%d falha(s).\n", falhas);
    return EXIT_FAILURE;
}
