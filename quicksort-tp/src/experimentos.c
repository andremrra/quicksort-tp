#include "experimentos.h"

#include "cronometro.h"
#include "ordenacao.h"
#include "validacao.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#define TAMANHO_DEMO 24
#define LIMIAR_DEMO  6

/*
 * Entradas da calibracao: tamanhos e semente DIFERENTES dos do experimento
 * principal, para o M nao ser escolhido nos mesmos testes da comparacao final.
 */
static const long TAMANHOS_CALIBRACAO[] = { 2000, 20000, 100000 };
static const Perfil PERFIS_CALIBRACAO[] = {
    PERFIL_ALEATORIO, PERFIL_REPETIDOS, PERFIL_ORDENADO, PERFIL_INVERSO
};
static const unsigned long long SEMENTE_CALIBRACAO = 0xCA11B8A7EULL;

#define QTD_TAMANHOS_CALIBRACAO ((int)(sizeof TAMANHOS_CALIBRACAO / sizeof TAMANHOS_CALIBRACAO[0]))
#define QTD_PERFIS_CALIBRACAO   ((int)(sizeof PERFIS_CALIBRACAO / sizeof PERFIS_CALIBRACAO[0]))

/* As tres versoes comparadas. */
typedef struct {
    const char *nome;
    FuncaoOrdenacao ordenar;
    bool usa_limiar;
} Algoritmo;

enum { QTD_ALGORITMOS = 3 };

static const Algoritmo ALGORITMOS[QTD_ALGORITMOS] = {
    { "tradicional",      quicksort_tradicional,      false },
    { "hibrido",          quicksort_hibrido,          true  },
    { "hibrido_mediana3", quicksort_hibrido_mediana3, true  },
};

/* Media, desvio-padrao (metodo de Welford) e minimo, calculados aos poucos. */
typedef struct {
    int quantidade;
    double media;
    double soma_desvios_quadrados;
    double minimo;
} Estatistica;

static void estatistica_adicionar(Estatistica *estatistica, double amostra)
{
    if (estatistica->quantidade == 0 || amostra < estatistica->minimo) {
        estatistica->minimo = amostra;
    }
    estatistica->quantidade++;
    const double diferenca = amostra - estatistica->media;
    estatistica->media += diferenca / estatistica->quantidade;
    estatistica->soma_desvios_quadrados += diferenca * (amostra - estatistica->media);
}

static double estatistica_desvio(const Estatistica *estatistica)
{
    if (estatistica->quantidade < 2) {
        return 0.0;
    }
    return sqrt(estatistica->soma_desvios_quadrados / (estatistica->quantidade - 1));
}

/* Resultado final de uma versao em uma entrada. */
typedef struct {
    double media_ms;
    double desvio_ms;
    Metricas metricas;
    bool valida;
} Medicao;

/*
 * Uma execucao cronometrada. Copiar o vetor e validar o resultado ficam FORA
 * do cronometro: so a chamada de ordenacao e medida. Devolve o tempo em ms.
 * `valida` so muda (para false) se a ordenacao estiver errada.
 */
static double rodada_cronometrada(FuncaoOrdenacao ordenar, const int *original, int *trabalho,
                                  long tamanho, long limiar, bool *valida)
{
    memcpy(trabalho, original, (size_t)tamanho * sizeof *trabalho);

    const double inicio = cronometro_segundos();
    ordenar(trabalho, tamanho, limiar, NULL);
    const double duracao = cronometro_segundos() - inicio;

    if (!ordenacao_valida(trabalho, original, tamanho)) {
        *valida = false;
    }
    return duracao * 1000.0;
}

/*
 * Mede as tres versoes sobre o MESMO vetor original (cada uma recebe uma copia
 * identica):
 *   1. uma execucao com contadores (nao cronometrada; serve de aquecimento);
 *   2. `repeticoes` execucoes cronometradas, sem contadores, alternando as
 *      versoes a cada repeticao para o ruido do sistema afetar todas igual.
 */
static void medir_todos(const int *original, int *trabalho, long tamanho, long limiar,
                        int repeticoes, Medicao resultados[QTD_ALGORITMOS])
{
    Estatistica estatisticas[QTD_ALGORITMOS];
    memset(estatisticas, 0, sizeof estatisticas);

    for (int a = 0; a < QTD_ALGORITMOS; a++) {
        resultados[a].valida = true;
        metricas_zerar(&resultados[a].metricas);

        memcpy(trabalho, original, (size_t)tamanho * sizeof *trabalho);
        ALGORITMOS[a].ordenar(trabalho, tamanho, limiar, &resultados[a].metricas);
        if (!ordenacao_valida(trabalho, original, tamanho)) {
            resultados[a].valida = false;
        }
    }

    for (int rep = 0; rep < repeticoes; rep++) {
        for (int a = 0; a < QTD_ALGORITMOS; a++) {
            estatistica_adicionar(&estatisticas[a],
                                  rodada_cronometrada(ALGORITMOS[a].ordenar, original, trabalho,
                                                      tamanho, limiar, &resultados[a].valida));
        }
    }

    for (int a = 0; a < QTD_ALGORITMOS; a++) {
        resultados[a].media_ms = estatisticas[a].media;
        resultados[a].desvio_ms = estatistica_desvio(&estatisticas[a]);
    }
}

static long maior_valor(const long *valores, int quantidade)
{
    long maior = valores[0];
    for (int i = 1; i < quantidade; i++) {
        if (valores[i] > maior) {
            maior = valores[i];
        }
    }
    return maior;
}

/* ---- Impressao e CSV ------------------------------------------------------ */

static void imprimir_cabecalho_tabela(void)
{
    printf("%-9s %-17s %12s %12s %16s %16s %8s %6s\n",
           "n", "algoritmo", "media(ms)", "desvio(ms)",
           "comparacoes", "movimentacoes", "prof.", "ok");
}

static void imprimir_linha_tabela(long tamanho, const Algoritmo *algoritmo,
                                  const Medicao *medicao)
{
    printf("%-9ld %-17s %12.4f %12.4f %16llu %16llu %8ld %6s\n",
           tamanho, algoritmo->nome, medicao->media_ms, medicao->desvio_ms,
           medicao->metricas.comparacoes, medicao->metricas.movimentacoes,
           medicao->metricas.profundidade_max, medicao->valida ? "sim" : "NAO");
}

static void escrever_cabecalho_csv(FILE *csv)
{
    fprintf(csv, "perfil,n,algoritmo,m,repeticoes,tempo_medio_ms,desvio_ms,"
                 "comparacoes,movimentacoes,profundidade_max,valido\n");
}

/*
 * Roda UM caso (um perfil em um tamanho): gera a entrada, mede as tres versoes,
 * imprime a tabela e grava no CSV. Soma em *invalidas as ordenacoes erradas.
 */
static bool executar_caso(Perfil perfil, long tamanho, int *original, int *trabalho,
                          long limiar, int repeticoes, unsigned long long semente,
                          FILE *csv, int *invalidas)
{
    if (!gerar_entrada(original, tamanho, perfil, semente + (unsigned long long)tamanho)) {
        fprintf(stderr, "erro: falha ao gerar o perfil %s (n = %ld)\n",
                nome_do_perfil(perfil), tamanho);
        return false;
    }

    Medicao resultados[QTD_ALGORITMOS];
    medir_todos(original, trabalho, tamanho, limiar, repeticoes, resultados);

    for (int a = 0; a < QTD_ALGORITMOS; a++) {
        imprimir_linha_tabela(tamanho, &ALGORITMOS[a], &resultados[a]);

        if (csv != NULL) {
            fprintf(csv, "%s,%ld,%s,%ld,%d,%.6f,%.6f,%llu,%llu,%ld,%d\n",
                    nome_do_perfil(perfil), tamanho, ALGORITMOS[a].nome,
                    ALGORITMOS[a].usa_limiar ? limiar : 0L, repeticoes,
                    resultados[a].media_ms, resultados[a].desvio_ms,
                    resultados[a].metricas.comparacoes, resultados[a].metricas.movimentacoes,
                    resultados[a].metricas.profundidade_max, resultados[a].valida ? 1 : 0);
        }
        if (!resultados[a].valida) {
            (*invalidas)++;
        }
    }
    return true;
}

/* ---- Experimento principal ------------------------------------------------ */

int executar_experimento(const ConfigExperimento *config)
{
    const long tamanho_maximo = maior_valor(config->tamanhos, config->qtd_tamanhos);
    int *original = malloc((size_t)tamanho_maximo * sizeof *original);
    int *trabalho = malloc((size_t)tamanho_maximo * sizeof *trabalho);
    if (original == NULL || trabalho == NULL) {
        fprintf(stderr, "erro: memoria insuficiente para %ld elementos\n", tamanho_maximo);
        free(original);
        free(trabalho);
        return -1;
    }

    if (config->csv != NULL) {
        escrever_cabecalho_csv(config->csv);
    }

    printf("Experimento: M = %ld, repeticoes = %d, semente = %llu\n",
           config->limiar, config->repeticoes, config->semente);

    int invalidas = 0;
    for (int p = 0; p < QTD_PERFIS; p++) {
        printf("\n== Perfil: %s ==\n", nome_do_perfil((Perfil)p));
        imprimir_cabecalho_tabela();

        for (int t = 0; t < config->qtd_tamanhos; t++) {
            if (!executar_caso((Perfil)p, config->tamanhos[t], original, trabalho,
                               config->limiar, config->repeticoes, config->semente,
                               config->csv, &invalidas)) {
                free(original);
                free(trabalho);
                return -1;
            }
            fflush(stdout); /* mostra o progresso na hora */
        }
    }

    free(original);
    free(trabalho);
    return invalidas;
}

/* ---- Calibracao de M ------------------------------------------------------ */

long calibrar_limiar(const ConfigCalibracao *config)
{
    const int qtd = config->qtd_candidatos;
    if (qtd < 1 || qtd > MAX_ITENS) {
        fprintf(stderr, "erro: quantidade de candidatos de M invalida\n");
        return 0;
    }

    const long tamanho_maximo = maior_valor(TAMANHOS_CALIBRACAO, QTD_TAMANHOS_CALIBRACAO);
    int *original = malloc((size_t)tamanho_maximo * sizeof *original);
    int *trabalho = malloc((size_t)tamanho_maximo * sizeof *trabalho);
    if (original == NULL || trabalho == NULL) {
        fprintf(stderr, "erro: memoria insuficiente para a calibracao\n");
        free(original);
        free(trabalho);
        return 0;
    }

    if (config->csv != NULL) {
        fprintf(config->csv, "perfil,n,m,repeticoes,tempo_minimo_ms,tempo_medio_ms,desvio_ms\n");
    }

    const unsigned long long semente = config->semente ^ SEMENTE_CALIBRACAO;
    double pontuacao[MAX_ITENS] = { 0.0 };  /* soma das razoes tempo/melhor tempo */
    int qtd_casos = 0;
    bool tudo_valido = true;

    /* Na calibracao usamos o MENOR tempo das repeticoes: um travamento
       isolado do sistema nao distorce a comparacao entre os valores de M. */
    printf("Calibracao de M (Quicksort hibrido, menor tempo entre as repeticoes, em ms)\n");
    printf("%-11s %-8s", "perfil", "n");
    for (int c = 0; c < qtd; c++) {
        char rotulo[24];
        snprintf(rotulo, sizeof rotulo, "M=%ld", config->candidatos[c]);
        printf(" %11s", rotulo);
    }
    printf("\n");

    for (int p = 0; p < QTD_PERFIS_CALIBRACAO; p++) {
        for (int t = 0; t < QTD_TAMANHOS_CALIBRACAO; t++) {
            const long tamanho = TAMANHOS_CALIBRACAO[t];
            gerar_entrada(original, tamanho, PERFIS_CALIBRACAO[p],
                          semente + (unsigned long long)tamanho);

            Estatistica estatisticas[MAX_ITENS];
            memset(estatisticas, 0, sizeof estatisticas);

            /* aquecimento (resultado descartado) */
            rodada_cronometrada(quicksort_hibrido, original, trabalho, tamanho,
                                config->candidatos[0], &tudo_valido);

            /* cada repeticao testa todos os candidatos em seguida */
            for (int rep = 0; rep < config->repeticoes; rep++) {
                for (int c = 0; c < qtd; c++) {
                    estatistica_adicionar(&estatisticas[c],
                                          rodada_cronometrada(quicksort_hibrido, original,
                                                              trabalho, tamanho,
                                                              config->candidatos[c],
                                                              &tudo_valido));
                }
            }

            /* melhor (menor) tempo deste caso, entre todos os candidatos */
            double melhor = estatisticas[0].minimo;
            for (int c = 1; c < qtd; c++) {
                if (estatisticas[c].minimo < melhor) {
                    melhor = estatisticas[c].minimo;
                }
            }

            printf("%-11s %-8ld", nome_do_perfil(PERFIS_CALIBRACAO[p]), tamanho);
            for (int c = 0; c < qtd; c++) {
                printf(" %11.4f", estatisticas[c].minimo);
                pontuacao[c] += (melhor > 0.0) ? estatisticas[c].minimo / melhor : 1.0;

                if (config->csv != NULL) {
                    fprintf(config->csv, "%s,%ld,%ld,%d,%.6f,%.6f,%.6f\n",
                            nome_do_perfil(PERFIS_CALIBRACAO[p]), tamanho,
                            config->candidatos[c], config->repeticoes,
                            estatisticas[c].minimo, estatisticas[c].media,
                            estatistica_desvio(&estatisticas[c]));
                }
            }
            printf("\n");
            fflush(stdout);
            qtd_casos++;
        }
    }

    free(original);
    free(trabalho);

    if (!tudo_valido) {
        fprintf(stderr, "erro: o Quicksort hibrido ordenou errado durante a calibracao\n");
        return 0;
    }

    /* o melhor M e o de menor pontuacao media */
    int melhor_indice = 0;
    printf("\nPontuacao de cada M (media do tempo relativo ao melhor M de cada caso; 1.000 = ideal)\n");
    for (int c = 0; c < qtd; c++) {
        pontuacao[c] /= qtd_casos;
        printf("  M = %-4ld  %.3f\n", config->candidatos[c], pontuacao[c]);
        if (pontuacao[c] < pontuacao[melhor_indice]) {
            melhor_indice = c;
        }
    }
    printf("M escolhido: %ld\n", config->candidatos[melhor_indice]);
    return config->candidatos[melhor_indice];
}

/* ---- Modos auxiliares ----------------------------------------------------- */

static void imprimir_vetor(const int *vetor, long tamanho)
{
    printf("[");
    for (long i = 0; i < tamanho; i++) {
        printf(i == 0 ? "%d" : " %d", vetor[i]);
    }
    printf("]");
}

void executar_demonstracao(unsigned long long semente)
{
    int original[TAMANHO_DEMO];
    int trabalho[TAMANHO_DEMO];

    gerar_entrada(original, TAMANHO_DEMO, PERFIL_REPETIDOS, semente);

    printf("Demonstracao (n = %d, M = %d)\n", TAMANHO_DEMO, LIMIAR_DEMO);
    printf("%-17s ", "original");
    imprimir_vetor(original, TAMANHO_DEMO);
    printf("\n");

    for (int a = 0; a < QTD_ALGORITMOS; a++) {
        Metricas metricas;
        metricas_zerar(&metricas);

        memcpy(trabalho, original, sizeof trabalho);
        ALGORITMOS[a].ordenar(trabalho, TAMANHO_DEMO, LIMIAR_DEMO, &metricas);

        printf("%-17s ", ALGORITMOS[a].nome);
        imprimir_vetor(trabalho, TAMANHO_DEMO);
        printf("\n%-17s comparacoes = %llu, movimentacoes = %llu, prof. = %ld, valido = %s\n",
               "", metricas.comparacoes, metricas.movimentacoes, metricas.profundidade_max,
               ordenacao_valida(trabalho, original, TAMANHO_DEMO) ? "sim" : "NAO");
    }
}

int comparar_perfil(long tamanho, Perfil perfil, long limiar, int repeticoes,
                    unsigned long long semente)
{
    int *original = malloc((size_t)tamanho * sizeof *original);
    int *trabalho = malloc((size_t)tamanho * sizeof *trabalho);
    if (original == NULL || trabalho == NULL) {
        fprintf(stderr, "erro: memoria insuficiente para %ld elementos\n", tamanho);
        free(original);
        free(trabalho);
        return -1;
    }

    printf("Perfil %s, n = %ld (M = %ld, repeticoes = %d)\n",
           nome_do_perfil(perfil), tamanho, limiar, repeticoes);
    imprimir_cabecalho_tabela();

    int invalidas = 0;
    if (!executar_caso(perfil, tamanho, original, trabalho, limiar, repeticoes, semente,
                       NULL, &invalidas)) {
        invalidas = -1;
    }

    free(original);
    free(trabalho);
    return invalidas;
}

int comparar_vetor(const int *vetor, long tamanho, long limiar, int repeticoes,
                   bool imprimir_ordenado)
{
    int *trabalho = malloc((size_t)(tamanho > 0 ? tamanho : 1) * sizeof *trabalho);
    if (trabalho == NULL) {
        fprintf(stderr, "erro: memoria insuficiente\n");
        return -1;
    }

    Medicao resultados[QTD_ALGORITMOS];
    medir_todos(vetor, trabalho, tamanho, limiar, repeticoes, resultados);

    printf("Entrada com %ld elementos (M = %ld, repeticoes = %d)\n", tamanho, limiar, repeticoes);
    imprimir_cabecalho_tabela();

    int invalidas = 0;
    for (int a = 0; a < QTD_ALGORITMOS; a++) {
        imprimir_linha_tabela(tamanho, &ALGORITMOS[a], &resultados[a]);
        if (!resultados[a].valida) {
            invalidas++;
        }
    }

    if (imprimir_ordenado) {
        memcpy(trabalho, vetor, (size_t)tamanho * sizeof *trabalho);
        ALGORITMOS[0].ordenar(trabalho, tamanho, limiar, NULL);
        printf("\nVetor ordenado:\n");
        imprimir_vetor(trabalho, tamanho);
        printf("\n");
    }

    free(trabalho);
    return invalidas;
}
