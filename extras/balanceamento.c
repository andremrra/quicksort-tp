/*
 * Experimento auxiliar (nao faz parte do programa principal).
 * Mede o balanceamento das particoes do Lomuto com pivo central e com
 * mediana de tres, em tres perfis (n = 50000).
 *
 * Para cada particao de pelo menos 100 elementos calcula a fracao de elementos
 * que ficou no MENOR lado (0,5 = particao perfeita, perto de 0 = muito ruim).
 * Mostra a media dessa fracao e quantas particoes ficaram abaixo de 10%.
 *
 * Compilar e rodar:
 *   gcc -O2 extras/balanceamento.c -o balanceamento
 *   ./balanceamento
 */
#include <stdio.h>
#include <stdlib.h>

static int usar_mediana;
static long particoes, desbalanceadas;
static double soma_menor_fracao;

static void trocar(int *v, long i, long j) { int t = v[i]; v[i] = v[j]; v[j] = t; }

static long mediana3(const int *v, long a, long b, long c)
{
    int x = v[a], y = v[b], z = v[c];
    if (x < y) { if (y < z) return b; return (x < z) ? c : a; }
    if (x < z) return a;
    return (y < z) ? c : b;
}

static void ordenar(int *v, long ini, long fim)
{
    while (ini < fim) {
        long meio = ini + (fim - ini) / 2;
        long p = usar_mediana ? mediana3(v, ini, meio, fim) : meio;
        trocar(v, p, fim);
        int pivo = v[fim];
        long f = ini;
        for (long j = ini; j < fim; j++)
            if (v[j] < pivo) { trocar(v, f, j); f++; }
        trocar(v, f, fim);

        long tam = fim - ini + 1;
        if (tam >= 100) {
            long esq = f - ini, dir = fim - f;
            long menor = esq < dir ? esq : dir;
            double frac = (double)menor / (double)(tam - 1);
            particoes++;
            soma_menor_fracao += frac;
            if (frac < 0.10) desbalanceadas++;
        }
        /* recursao no lado menor, laco no maior (so para este experimento) */
        if (f - ini < fim - f) { ordenar(v, ini, f - 1); ini = f + 1; }
        else { ordenar(v, f + 1, fim); fim = f - 1; }
    }
}

static unsigned long long estado = 42;
static unsigned long long prox(void)
{
    unsigned long long z = (estado += 0x9E3779B97F4A7C15ULL);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
    return z ^ (z >> 31);
}

int main(void)
{
    const long n = 50000;
    const char *nomes[] = { "aleatorio", "ordenado", "inverso" };
    int *v = malloc(n * sizeof *v);

    for (int perfil = 0; perfil < 3; perfil++) {
        for (int med = 0; med < 2; med++) {
            for (long i = 0; i < n; i++)
                v[i] = perfil == 0 ? (int)(prox() % 1000000000ULL) : perfil == 1 ? (int)i : (int)(n - i);
            usar_mediana = med;
            particoes = desbalanceadas = 0;
            soma_menor_fracao = 0;
            ordenar(v, 0, n - 1);
            printf("%-10s %-10s particoes(>=100)=%6ld  menor lado medio=%5.1f%%  desbalanceadas(<10%%)=%5.1f%%\n",
                   nomes[perfil], med ? "mediana3" : "central", particoes,
                   100.0 * soma_menor_fracao / (double)particoes,
                   100.0 * (double)desbalanceadas / (double)particoes);
        }
    }
    free(v);
    return 0;
}
