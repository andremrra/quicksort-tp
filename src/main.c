/*
 * Ponto de entrada.
 *   - Sem argumentos: abre o menu interativo.
 *   - Com argumentos: roda direto (bom para automatizar). Veja --ajuda.
 */
#include "entradas.h"
#include "experimentos.h"
#include "menu.h"

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef enum {
    MODO_TUDO,         /* calibra M e roda o experimento (padrao) */
    MODO_CALIBRAR,     /* so calibra M                            */
    MODO_EXPERIMENTO,  /* so o experimento, com M informado       */
    MODO_DEMO,         /* vetor pequeno                           */
    MODO_ARQUIVO       /* massa de teste em arquivo               */
} Modo;

/* Tudo o que pode ser configurado pela linha de comando. */
typedef struct {
    Modo modo;
    long tamanhos[MAX_ITENS];
    int qtd_tamanhos;
    long candidatos[MAX_ITENS];
    int qtd_candidatos;
    int repeticoes;
    long limiar;                    /* 0 = nao informado */
    unsigned long long semente;
    const char *arquivo_resultados;
    const char *arquivo_calibracao;
    const char *arquivo_entrada;
    bool imprimir_ordenado;
} Opcoes;

static void imprimir_ajuda(const char *programa)
{
    printf(
        "Uso: %s [modo] [opcoes]\n"
        "\n"
        "Sem argumentos abre o menu interativo.\n"
        "\n"
        "Modos:\n"
        "  tudo (padrao)     calibra M e roda o experimento completo\n"
        "  calibrar          so calibra M (Quicksort hibrido)\n"
        "  experimento       so o experimento (usa --m, padrao %ld)\n"
        "  demo              ordena um vetor pequeno com cada versao\n"
        "  arquivo <caminho> roda as tres versoes em inteiros lidos de um arquivo\n"
        "  menu              abre o menu interativo\n"
        "\n"
        "Opcoes:\n"
        "  --tamanhos a,b,c     tamanhos das entradas (padrao 1000,5000,10000,50000)\n"
        "  --candidatos a,b,c   valores de M a calibrar (padrao 5,10,20,30,50)\n"
        "  --repeticoes N       repeticoes cronometradas (padrao %d, minimo %d)\n"
        "  --m M                valor de M; em 'tudo' dispensa a calibracao\n"
        "  --semente S          semente dos geradores (padrao %llu)\n"
        "  --resultados ARQ     CSV do experimento (padrao %s)\n"
        "  --calibracao ARQ     CSV da calibracao (padrao %s)\n"
        "  --imprimir           no modo 'arquivo', imprime o vetor ordenado\n"
        "  --ajuda              mostra esta mensagem\n",
        programa, PADRAO_LIMIAR, PADRAO_REPETICOES, MIN_REPETICOES, PADRAO_SEMENTE,
        ARQUIVO_BENCHMARK_PADRAO, ARQUIVO_CALIBRACAO_PADRAO);
}

/* ---- Leitura dos argumentos ----------------------------------------------- */

/* Converte "1000,5000,10000" em um vetor de numeros positivos. */
static bool ler_lista(const char *texto, long *valores, int capacidade, int *quantidade)
{
    int lidos = 0;
    const char *posicao = texto;

    while (*posicao != '\0') {
        char *fim;
        const long valor = strtol(posicao, &fim, 10);
        if (fim == posicao || valor <= 0 || lidos == capacidade) {
            return false;
        }
        valores[lidos++] = valor;

        if (*fim == ',') {
            fim++;
        } else if (*fim != '\0') {
            return false;
        }
        posicao = fim;
    }

    *quantidade = lidos;
    return lidos > 0;
}

static bool ler_positivo(const char *texto, long *valor)
{
    char *fim;
    const long lido = strtol(texto, &fim, 10);
    if (fim == texto || *fim != '\0' || lido <= 0) {
        return false;
    }
    *valor = lido;
    return true;
}

static Opcoes opcoes_padrao(void)
{
    static const long tamanhos[] = TAMANHOS_PADRAO;
    static const long candidatos[] = CANDIDATOS_PADRAO;

    Opcoes opcoes;
    memset(&opcoes, 0, sizeof opcoes);
    opcoes.modo = MODO_TUDO;
    opcoes.qtd_tamanhos = (int)(sizeof tamanhos / sizeof tamanhos[0]);
    memcpy(opcoes.tamanhos, tamanhos, sizeof tamanhos);
    opcoes.qtd_candidatos = (int)(sizeof candidatos / sizeof candidatos[0]);
    memcpy(opcoes.candidatos, candidatos, sizeof candidatos);
    opcoes.repeticoes = PADRAO_REPETICOES;
    opcoes.semente = PADRAO_SEMENTE;
    opcoes.arquivo_resultados = ARQUIVO_BENCHMARK_PADRAO;
    opcoes.arquivo_calibracao = ARQUIVO_CALIBRACAO_PADRAO;
    return opcoes;
}

/* Le o primeiro argumento, se ele for o nome de um modo. */
static bool ler_modo(int argc, char **argv, int *proximo, Opcoes *opcoes)
{
    if (strncmp(argv[1], "--", 2) == 0) {
        return true; /* nao e modo: fica o padrao */
    }

    const char *nome = argv[1];
    *proximo = 2;

    if (strcmp(nome, "tudo") == 0) {
        opcoes->modo = MODO_TUDO;
    } else if (strcmp(nome, "calibrar") == 0) {
        opcoes->modo = MODO_CALIBRAR;
    } else if (strcmp(nome, "experimento") == 0) {
        opcoes->modo = MODO_EXPERIMENTO;
    } else if (strcmp(nome, "demo") == 0) {
        opcoes->modo = MODO_DEMO;
    } else if (strcmp(nome, "arquivo") == 0) {
        opcoes->modo = MODO_ARQUIVO;
        if (argc < 3) {
            fprintf(stderr, "erro: o modo 'arquivo' precisa do caminho do arquivo\n");
            return false;
        }
        opcoes->arquivo_entrada = argv[2];
        *proximo = 3;
    } else {
        fprintf(stderr, "erro: modo desconhecido '%s'\n", nome);
        return false;
    }
    return true;
}

static bool ler_argumentos(int argc, char **argv, Opcoes *opcoes)
{
    *opcoes = opcoes_padrao();

    int i = 1;
    if (!ler_modo(argc, argv, &i, opcoes)) {
        return false;
    }

    for (; i < argc; i++) {
        const char *opcao = argv[i];

        if (strcmp(opcao, "--imprimir") == 0) {
            opcoes->imprimir_ordenado = true;
            continue;
        }

        /* as demais opcoes precisam de um valor logo depois */
        if (i + 1 >= argc) {
            fprintf(stderr, "erro: a opcao '%s' precisa de um valor\n", opcao);
            return false;
        }
        const char *valor = argv[++i];

        if (strcmp(opcao, "--tamanhos") == 0) {
            if (!ler_lista(valor, opcoes->tamanhos, MAX_ITENS, &opcoes->qtd_tamanhos)) {
                fprintf(stderr, "erro: lista de tamanhos invalida: '%s'\n", valor);
                return false;
            }
        } else if (strcmp(opcao, "--candidatos") == 0) {
            if (!ler_lista(valor, opcoes->candidatos, MAX_ITENS, &opcoes->qtd_candidatos)) {
                fprintf(stderr, "erro: lista de candidatos invalida: '%s'\n", valor);
                return false;
            }
        } else if (strcmp(opcao, "--repeticoes") == 0) {
            long repeticoes;
            if (!ler_positivo(valor, &repeticoes)) {
                fprintf(stderr, "erro: numero de repeticoes invalido: '%s'\n", valor);
                return false;
            }
            opcoes->repeticoes = (int)repeticoes;
        } else if (strcmp(opcao, "--m") == 0) {
            if (!ler_positivo(valor, &opcoes->limiar)) {
                fprintf(stderr, "erro: valor de M invalido: '%s'\n", valor);
                return false;
            }
        } else if (strcmp(opcao, "--semente") == 0) {
            opcoes->semente = strtoull(valor, NULL, 10);
        } else if (strcmp(opcao, "--resultados") == 0) {
            opcoes->arquivo_resultados = valor;
        } else if (strcmp(opcao, "--calibracao") == 0) {
            opcoes->arquivo_calibracao = valor;
        } else {
            fprintf(stderr, "erro: opcao desconhecida '%s'\n", opcao);
            return false;
        }
    }
    return true;
}

/* ---- Execucao dos modos --------------------------------------------------- */

static FILE *abrir_para_escrita(const char *caminho)
{
    FILE *arquivo = fopen(caminho, "w");
    if (arquivo == NULL) {
        fprintf(stderr, "erro: nao foi possivel criar '%s'\n", caminho);
    }
    return arquivo;
}

/* Imprime compilador e arquitetura (vai para a secao "ambiente" do artigo). */
static void imprimir_ambiente(void)
{
    printf("Ambiente: ");
#if defined(__VERSION__)
    printf("compilador %s, ", __VERSION__);
#elif defined(_MSC_VER)
    printf("compilador MSVC %d, ", _MSC_VER);
#endif
    printf("%d bits\n", (int)(sizeof(void *) * 8));
}

/* Devolve o M escolhido ou 0 se der erro. */
static long executar_calibracao(const Opcoes *opcoes)
{
    FILE *csv = abrir_para_escrita(opcoes->arquivo_calibracao);
    if (csv == NULL) {
        return 0;
    }

    const ConfigCalibracao config = {
        opcoes->candidatos, opcoes->qtd_candidatos,
        opcoes->repeticoes, opcoes->semente, csv
    };
    const long limiar = calibrar_limiar(&config);
    fclose(csv);

    if (limiar > 0) {
        printf("Calibracao gravada em %s\n", opcoes->arquivo_calibracao);
    }
    return limiar;
}

static int executar_modo_experimento(const Opcoes *opcoes, long limiar)
{
    FILE *csv = abrir_para_escrita(opcoes->arquivo_resultados);
    if (csv == NULL) {
        return EXIT_FAILURE;
    }

    const ConfigExperimento config = {
        opcoes->tamanhos, opcoes->qtd_tamanhos, opcoes->repeticoes,
        limiar, opcoes->semente, csv
    };
    const int invalidas = executar_experimento(&config);
    fclose(csv);

    if (invalidas != 0) {
        fprintf(stderr, "\nFALHA: ordenacao(oes) invalida(s) ou erro de execucao\n");
        return EXIT_FAILURE;
    }
    printf("\nTodas as ordenacoes foram validadas. Resultados gravados em %s\n",
           opcoes->arquivo_resultados);
    return EXIT_SUCCESS;
}

static int executar_modo_arquivo(const Opcoes *opcoes, long limiar)
{
    int *vetor = NULL;
    long tamanho = 0;
    bool tinha_cabecalho = false;

    if (!ler_entrada_de_arquivo(opcoes->arquivo_entrada, &vetor, &tamanho, &tinha_cabecalho)) {
        fprintf(stderr, "erro: nao foi possivel ler inteiros de '%s'\n", opcoes->arquivo_entrada);
        return EXIT_FAILURE;
    }
    if (tinha_cabecalho) {
        printf("Primeiro numero tratado como cabecalho N (%ld elementos).\n", tamanho);
    }

    const int invalidas = comparar_vetor(vetor, tamanho, limiar, opcoes->repeticoes,
                                         opcoes->imprimir_ordenado);
    free(vetor);
    return invalidas == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}

int main(int argc, char **argv)
{
    /* sem argumentos: menu */
    if (argc == 1 || strcmp(argv[1], "menu") == 0) {
        executar_menu();
        return EXIT_SUCCESS;
    }

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--ajuda") == 0 || strcmp(argv[i], "-h") == 0) {
            imprimir_ajuda(argv[0]);
            return EXIT_SUCCESS;
        }
    }

    Opcoes opcoes;
    if (!ler_argumentos(argc, argv, &opcoes)) {
        fprintf(stderr, "\n");
        imprimir_ajuda(argv[0]);
        return EXIT_FAILURE;
    }

    if (opcoes.repeticoes < MIN_REPETICOES) {
        fprintf(stderr, "aviso: o enunciado exige pelo menos %d repeticoes (usando %d)\n",
                MIN_REPETICOES, opcoes.repeticoes);
    }

    imprimir_ambiente();

    switch (opcoes.modo) {
    case MODO_DEMO:
        executar_demonstracao(opcoes.semente);
        return EXIT_SUCCESS;

    case MODO_CALIBRAR:
        return executar_calibracao(&opcoes) > 0 ? EXIT_SUCCESS : EXIT_FAILURE;

    case MODO_EXPERIMENTO:
        return executar_modo_experimento(&opcoes,
                                         opcoes.limiar > 0 ? opcoes.limiar : PADRAO_LIMIAR);

    case MODO_ARQUIVO:
        return executar_modo_arquivo(&opcoes, opcoes.limiar > 0 ? opcoes.limiar : PADRAO_LIMIAR);

    case MODO_TUDO:
    default: {
        long limiar = opcoes.limiar;
        if (limiar == 0) {          /* M nao informado: calibra primeiro */
            limiar = executar_calibracao(&opcoes);
            if (limiar == 0) {
                return EXIT_FAILURE;
            }
            printf("\n");
        }
        return executar_modo_experimento(&opcoes, limiar);
    }
    }
}
