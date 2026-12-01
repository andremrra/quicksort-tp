#include "menu.h"

#include "entradas.h"
#include "experimentos.h"

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define LIMITE_TAMANHO 50000000L /* maior vetor aceito na opcao 2 */

/* O que o menu "lembra" entre uma opcao e outra. */
typedef struct {
    int repeticoes;
    long limiar;      /* valor de M; 0 = ainda nao calibrado */
} Estado;

/* ---- Leitura do teclado --------------------------------------------------- */

/* Mostra a pergunta e le uma linha. Devolve false se a entrada acabou (Ctrl+Z / Ctrl+D). */
static bool ler_linha(const char *pergunta, char *texto, size_t capacidade)
{
    printf("%s", pergunta);
    fflush(stdout);

    if (fgets(texto, (int)capacidade, stdin) == NULL) {
        return false;
    }

    size_t tamanho = strlen(texto);
    if (tamanho > 0 && texto[tamanho - 1] == '\n') {
        texto[--tamanho] = '\0';
    } else {
        /* linha maior que o buffer: descarta o resto dela */
        int caractere;
        while ((caractere = getchar()) != '\n' && caractere != EOF) {
        }
    }
    if (tamanho > 0 && texto[tamanho - 1] == '\r') {
        texto[tamanho - 1] = '\0';
    }
    return true;
}

/* Pergunta ate o usuario digitar um inteiro entre minimo e maximo. */
static bool ler_numero(const char *pergunta, long minimo, long maximo, long *valor)
{
    char texto[64];

    while (ler_linha(pergunta, texto, sizeof texto)) {
        char *fim;
        const long lido = strtol(texto, &fim, 10);
        if (fim != texto && *fim == '\0' && lido >= minimo && lido <= maximo) {
            *valor = lido;
            return true;
        }
        printf("Digite um numero inteiro entre %ld e %ld.\n", minimo, maximo);
    }
    return false;
}

static void esperar_enter(void)
{
    char texto[64];
    ler_linha("\nPressione Enter para voltar ao menu...", texto, sizeof texto);
}

/* ---- Passos reutilizados pelas opcoes ------------------------------------- */

/* Calibra M, grava calibracao.csv e devolve o M escolhido (0 se falhar). */
static long calibrar_e_gravar(int repeticoes)
{
    static const long candidatos[] = CANDIDATOS_PADRAO;

    FILE *csv = fopen(ARQUIVO_CALIBRACAO_PADRAO, "w");
    if (csv == NULL) {
        fprintf(stderr, "erro: nao foi possivel criar %s\n", ARQUIVO_CALIBRACAO_PADRAO);
        return 0;
    }

    const ConfigCalibracao config = {
        candidatos, (int)(sizeof candidatos / sizeof candidatos[0]),
        repeticoes, PADRAO_SEMENTE, csv
    };
    const long limiar = calibrar_limiar(&config);
    fclose(csv);

    if (limiar > 0) {
        printf("Calibracao gravada em %s\n", ARQUIVO_CALIBRACAO_PADRAO);
    }
    return limiar;
}

/* Se M ainda nao foi definido, calibra agora. Devolve false se nao conseguir. */
static bool garantir_limiar(Estado *estado)
{
    if (estado->limiar == 0) {
        printf("M ainda nao definido: calibrando...\n\n");
        estado->limiar = calibrar_e_gravar(estado->repeticoes);
        printf("\n");
    }
    return estado->limiar > 0;
}

/* ---- Opcoes do menu ------------------------------------------------------- */

static void opcao_experimento_completo(Estado *estado)
{
    static const long tamanhos[] = TAMANHOS_PADRAO;

    if (!garantir_limiar(estado)) {
        return;
    }

    FILE *csv = fopen(ARQUIVO_BENCHMARK_PADRAO, "w");
    if (csv == NULL) {
        fprintf(stderr, "erro: nao foi possivel criar %s\n", ARQUIVO_BENCHMARK_PADRAO);
        return;
    }

    const ConfigExperimento config = {
        tamanhos, (int)(sizeof tamanhos / sizeof tamanhos[0]),
        estado->repeticoes, estado->limiar, PADRAO_SEMENTE, csv
    };
    const int invalidas = executar_experimento(&config);
    fclose(csv);

    if (invalidas == 0) {
        printf("\nTodas as ordenacoes foram validadas. Resultados em %s\n",
               ARQUIVO_BENCHMARK_PADRAO);
    } else {
        printf("\nFALHA: houve ordenacoes invalidas ou erro de execucao.\n");
    }
}

static void opcao_comparar_perfil(Estado *estado)
{
    long tamanho, perfil;

    if (!ler_numero("Tamanho do vetor: ", 1, LIMITE_TAMANHO, &tamanho)) {
        return;
    }
    printf("1 - Aleatorio\n2 - Ordenado\n3 - Inverso\n4 - Muitos repetidos\n5 - Pior caso\n");
    if (!ler_numero("Perfil: ", 1, QTD_PERFIS, &perfil)) {
        return;
    }
    if (!garantir_limiar(estado)) {
        return;
    }

    comparar_perfil(tamanho, (Perfil)(perfil - 1), estado->limiar, estado->repeticoes,
                    PADRAO_SEMENTE);
}

static void opcao_testar_arquivo(Estado *estado)
{
    char caminho[1024], resposta[16];

    if (!ler_linha("Caminho do arquivo (sem aspas): ", caminho, sizeof caminho)) {
        return;
    }

    int *vetor = NULL;
    long tamanho = 0;
    bool tinha_cabecalho = false;
    if (!ler_entrada_de_arquivo(caminho, &vetor, &tamanho, &tinha_cabecalho)) {
        printf("Nao foi possivel ler inteiros de '%s'.\n", caminho);
        return;
    }
    if (tinha_cabecalho) {
        printf("Primeiro numero tratado como cabecalho N (%ld elementos).\n", tamanho);
    }

    if (!garantir_limiar(estado)) {
        free(vetor);
        return;
    }
    if (!ler_linha("Imprimir o vetor ordenado? (s/n): ", resposta, sizeof resposta)) {
        free(vetor);
        return;
    }

    const bool imprimir = resposta[0] == 's' || resposta[0] == 'S';
    comparar_vetor(vetor, tamanho, estado->limiar, estado->repeticoes, imprimir);
    free(vetor);
}

static void opcao_calibrar(Estado *estado)
{
    const long limiar = calibrar_e_gravar(estado->repeticoes);
    if (limiar > 0) {
        estado->limiar = limiar;
    } else {
        printf("A calibracao falhou.\n");
    }
}

static void opcao_graficos(void)
{
    /* Chama o script Python. No Windows tenta "python" e depois "py";
       no Linux/macOS tenta "python3" e depois "python". */
    printf("Gerando graficos (precisa de Python e matplotlib)...\n");
    fflush(stdout); /* mostra a mensagem antes da saida do Python */
#if defined(_WIN32)
    const char *primeiro = "python scripts/graficos.py";
    const char *segundo = "py scripts/graficos.py";
#else
    const char *primeiro = "python3 scripts/graficos.py";
    const char *segundo = "python scripts/graficos.py";
#endif
    if (system(primeiro) != 0 && system(segundo) != 0) {
        printf("Nao foi possivel gerar os graficos. Rode primeiro o experimento completo\n"
               "e confira se Python e matplotlib estao instalados (veja o README).\n");
    }
}

static void opcao_configurar(Estado *estado)
{
    long repeticoes, limiar;

    printf("Repeticoes atuais: %d\n", estado->repeticoes);
    if (!ler_numero("Novas repeticoes (minimo 5): ", MIN_REPETICOES, 1000000, &repeticoes)) {
        return;
    }
    estado->repeticoes = (int)repeticoes;

    /* M precisa ser 0 (calibrar sozinho) ou pelo menos 2 */
    for (;;) {
        if (!ler_numero("Valor de M (0 = calibrar automaticamente): ", 0, 1000000, &limiar)) {
            return;
        }
        if (limiar != 1) {
            break;
        }
        printf("M deve ser 0 ou pelo menos 2.\n");
    }
    estado->limiar = limiar;
}

/* ---- Laco principal ------------------------------------------------------- */

void executar_menu(void)
{
    Estado estado = { PADRAO_REPETICOES, 0 };

    for (;;) {
        printf("\n=== ESTUDO COMPARATIVO DO QUICKSORT ===\n"
               "1 - Experimento completo (gera os CSVs)\n"
               "2 - Comparar um tamanho e um perfil\n"
               "3 - Testar um arquivo (massa da defesa)\n"
               "4 - Calibrar M\n"
               "5 - Demonstracao com vetor pequeno\n"
               "6 - Gerar graficos\n"
               "7 - Configurar repeticoes e M\n"
               "0 - Sair\n");
        printf("Repeticoes: %d | M: ", estado.repeticoes);
        if (estado.limiar > 0) {
            printf("%ld\n", estado.limiar);
        } else {
            printf("sera calibrado\n");
        }

        long escolha;
        if (!ler_numero("Escolha: ", 0, 7, &escolha) || escolha == 0) {
            return;
        }

        printf("\n");
        switch (escolha) {
        case 1: opcao_experimento_completo(&estado); break;
        case 2: opcao_comparar_perfil(&estado);      break;
        case 3: opcao_testar_arquivo(&estado);       break;
        case 4: opcao_calibrar(&estado);             break;
        case 5: executar_demonstracao(PADRAO_SEMENTE); break;
        case 6: opcao_graficos();                    break;
        case 7: opcao_configurar(&estado);           break;
        default: break;
        }
        esperar_enter();
    }
}
