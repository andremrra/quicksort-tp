#ifndef METRICAS_H
#define METRICAS_H

/*
 * Contadores de operacoes. A convencao e a MESMA para as tres versoes:
 *
 *  - comparacoes: cada vez que dois elementos do vetor sao comparados
 *    (inclui comparar com o pivo e as comparacoes da mediana de tres).
 *    Comparacoes de indices (controle dos lacos) nao contam.
 *
 *  - movimentacoes: cada escrita de um elemento no vetor.
 *    Uma troca (swap) conta 2; um deslocamento do Insertion Sort conta 1;
 *    colocar a chave no lugar final conta 1 (so se ela mudou de posicao).
 *
 *  - profundidade_max: maior profundidade da recursao (a 1a chamada vale 1).
 *
 * As funcoes de ordenacao recebem um ponteiro para Metricas.
 * Se for NULL, nada e contado (assim o tempo e medido sem esse custo).
 */
typedef struct {
    unsigned long long comparacoes;
    unsigned long long movimentacoes;
    long profundidade_max;
} Metricas;

static inline void metricas_zerar(Metricas *metricas)
{
    metricas->comparacoes = 0;
    metricas->movimentacoes = 0;
    metricas->profundidade_max = 0;
}

static inline void contar_comparacao(Metricas *metricas)
{
    if (metricas) {
        metricas->comparacoes++;
    }
}

static inline void contar_movimentacoes(Metricas *metricas, unsigned long long quantidade)
{
    if (metricas) {
        metricas->movimentacoes += quantidade;
    }
}

static inline void registrar_profundidade(Metricas *metricas, long profundidade)
{
    if (metricas && profundidade > metricas->profundidade_max) {
        metricas->profundidade_max = profundidade;
    }
}

#endif /* METRICAS_H */
