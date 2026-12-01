ifeq ($(origin CC),default)
    CC = gcc
endif
CFLAGS  ?= -std=c11 -O2 -Wall -Wextra -Wpedantic
LDLIBS  += -lm

# No Windows (MinGW) a pilha padrao tem 1 MB. No pior caso do Quicksort
# tradicional a recursao tem profundidade ~n, entao aumentamos para 256 MB.
ifeq ($(OS),Windows_NT)
    EXE      = .exe
    LDFLAGS += -Wl,--stack,268435456
endif

PROGRAMA = quicksort_tp$(EXE)
TESTADOR = teste_ordenacao$(EXE)

# arquivos usados tanto pelo programa quanto pelos testes
FONTES_BASE = src/ordenacao.c src/entradas.c src/validacao.c
FONTES_PROG = $(FONTES_BASE) src/cronometro.c src/experimentos.c src/menu.c src/main.c

.PHONY: all teste executar limpar

all: $(PROGRAMA)

$(PROGRAMA): $(FONTES_PROG) $(wildcard src/*.h)
	$(CC) $(CFLAGS) $(FONTES_PROG) -o $@ $(LDFLAGS) $(LDLIBS)

$(TESTADOR): tests/teste_ordenacao.c $(FONTES_BASE) $(wildcard src/*.h)
	$(CC) $(CFLAGS) -Isrc tests/teste_ordenacao.c $(FONTES_BASE) -o $@ $(LDFLAGS) $(LDLIBS)

teste: $(TESTADOR)
	$(CURDIR)/$(TESTADOR)

executar: $(PROGRAMA)
	$(CURDIR)/$(PROGRAMA)

limpar:
	-$(RM) $(PROGRAMA) $(TESTADOR) benchmark.csv calibracao.csv
