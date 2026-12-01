#define _POSIX_C_SOURCE 200809L

#include "cronometro.h"

#if defined(_WIN32)

#include <windows.h>

/* Windows: contador de alta resolucao (QueryPerformanceCounter). */
double cronometro_segundos(void)
{
    static LARGE_INTEGER frequencia;
    LARGE_INTEGER contador;

    if (frequencia.QuadPart == 0) {
        QueryPerformanceFrequency(&frequencia);
    }
    QueryPerformanceCounter(&contador);
    return (double)contador.QuadPart / (double)frequencia.QuadPart;
}

#else

#include <time.h>

/* Linux/macOS: relogio monotonico (nao volta nem pula). */
double cronometro_segundos(void)
{
    struct timespec agora;
    clock_gettime(CLOCK_MONOTONIC, &agora);
    return (double)agora.tv_sec + (double)agora.tv_nsec * 1e-9;
}

#endif
