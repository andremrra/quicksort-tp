#ifndef ENTRADAS_H
#define ENTRADAS_H

#include <stdbool.h>

/* Tipos de massa de teste (itens 4.1 a-e do enunciado). */
typedef enum {
    PERFIL_ALEATORIO,   /* (a) elementos aleatorios                       */
    PERFIL_ORDENADO,    /* (b) ja ordenados                               */
    PERFIL_INVERSO,     /* (c) ordem inversa                              */
    PERFIL_REPETIDOS,   /* (d) muitos elementos repetidos                 */
    PERFIL_PIOR_CASO,   /* (e) pior caso do Quicksort tradicional         */
    QTD_PERFIS
} Perfil;

/* Nome curto do perfil (usado nas tabelas e nos CSVs). */
const char *nome_do_perfil(Perfil perfil);

/*
 * Preenche vetor[0..tamanho-1] com o perfil pedido.
 * A semente torna a geracao reprodutivel (mesma semente = mesmo vetor).
 * Devolve false so se faltar memoria.
 *
 * PERFIL_PIOR_CASO:
 *   O Quicksort tradicional (pivo central + Lomuto) fica quadratico quando,
 *   em TODA particao, o pivo e o MENOR elemento do subvetor: uma parte sai
 *   vazia e a outra com tamanho-1 elementos. Isso gera
 *   (n-1) + (n-2) + ... + 1 = n(n-1)/2 comparacoes e recursao de
 *   profundidade n. A entrada e montada simulando as trocas do proprio
 *   algoritmo (veja preencher_pior_caso em entradas.c).
 */
bool gerar_entrada(int *vetor, long tamanho, Perfil perfil, unsigned long long semente);

/*
 * Le inteiros de um arquivo texto (separados por espaco ou quebra de linha).
 * Se o primeiro numero for igual a quantidade de numeros que vem depois,
 * ele e tratado como o "N" do cabecalho e descartado (*tinha_cabecalho = true).
 * Em caso de sucesso, *vetor e alocado com malloc (quem chamou faz free).
 * Devolve false se o arquivo nao abrir ou tiver algo que nao e inteiro.
 */
bool ler_entrada_de_arquivo(const char *caminho, int **vetor, long *tamanho,
                            bool *tinha_cabecalho);

#endif /* ENTRADAS_H */
