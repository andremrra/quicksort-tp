# TP – Estudo comparativo de versões do Quicksort

Projeto e Análise de Algoritmos. Três versões do Quicksort em C, um programa de experimentos com
menu interativo e um script que gera os gráficos para o artigo.

Autor: André Luiz Santos Moreira da Silva

## Reproduzir os resultados do artigo

Os dados usados no artigo estão em `resultados/` (`benchmark.csv`, `calibracao.csv` e a saída do
programa). Para gerar tudo de novo, com Windows/PowerShell, GCC (MinGW-W64) e Python 3 com matplotlib:

```powershell
mingw32-make
.\quicksort_tp.exe tudo --repeticoes 20
python scripts\graficos.py
python scripts\graficos.py benchmark.csv calibracao.csv artigo\figuras --artigo
python scripts\tabelas_latex.py
```

Os tempos mudam um pouco de uma máquina para outra; as contagens de comparações e movimentações são
exatas e se repetem (mesma semente). Os gráficos e tabelas do artigo são gerados desses CSVs.

| Versão | Função | Pivô | Insertion Sort |
|---|---|---|---|
| (a) tradicional | `quicksort_tradicional` | elemento central | não |
| (b) híbrido | `quicksort_hibrido` | elemento central | subvetores com menos de M elementos |
| (c) híbrido + mediana de três | `quicksort_hibrido_mediana3` | mediana(primeiro, central, último) | subvetores com menos de M elementos |

(a) e (b) usam a mesma política de pivô, como o enunciado exige; só (c) a altera.

## Estrutura

```
src/
  ordenacao.c/.h    as três versões (um núcleo recursivo, configurado por pivô e limiar M)
  metricas.h        contadores de comparações, movimentações e profundidade
  entradas.c/.h     geração dos 5 perfis de entrada e leitura de arquivo
  validacao.c/.h    confere se o vetor ficou ordenado e com os mesmos elementos
  cronometro.c/.h   relógio de alta resolução
  experimentos.c/.h calibração de M, experimento completo, comparações, demonstração
  menu.c/.h         menu interativo
  main.c            linha de comando
scripts/graficos.py     gráficos a partir dos CSVs (matplotlib); com --artigo gera as figuras do artigo
scripts/tabelas_latex.py tabelas do artigo em LaTeX, a partir dos CSVs
extras/balanceamento.c  mede o equilíbrio das partições (pivô central x mediana de três)
tests/                  testes de correção
dados/                  arquivo de exemplo para a defesa
graficos/               gráficos gerados (PNG e PDF)
artigo/                 artigo em LaTeX (template SBC), tabelas e figuras
```

## Compilar

Precisa de um compilador C (gcc/MinGW-w64) e, para os gráficos, de Python 3 com matplotlib.

```powershell
mingw32-make            # gera quicksort_tp.exe
mingw32-make teste      # testes de correção
python -m pip install matplotlib
```

No Linux/macOS use `make` no lugar de `mingw32-make`. Sem make:

```sh
gcc -std=c11 -O2 -Wall -Wextra src/*.c -o quicksort_tp -lm
# Windows/MinGW: acrescente -Wl,--stack,268435456  (pilha maior, veja "Pilha")
```

> Registre no artigo as opções de compilação usadas (`-O2` por padrão).

No VS Code: `Ctrl+Shift+B` compila, a tarefa **testar** roda os testes, **abrir menu** executa o
programa e **gerar graficos** cria as imagens. F5 depura.

## Como usar

### Menu (sem argumentos)

```powershell
.\quicksort_tp.exe
```

| Opção | O que faz |
|---|---|
| 1 | Experimento completo: calibra M (se preciso) e grava `benchmark.csv` |
| 2 | Compara as três versões em um tamanho e perfil à sua escolha |
| 3 | Testa um arquivo de inteiros (massa da defesa) |
| 4 | Calibra M e grava `calibracao.csv` |
| 5 | Demonstração com vetor de 24 elementos |
| 6 | Gera os gráficos na pasta `graficos/` |
| 7 | Configura repetições e M |

### Linha de comando

```powershell
.\quicksort_tp.exe tudo --repeticoes 20     # calibra M + experimento completo
.\quicksort_tp.exe calibrar
.\quicksort_tp.exe experimento --m 30
.\quicksort_tp.exe demo
.\quicksort_tp.exe arquivo dados/entrada_exemplo.txt --imprimir
.\quicksort_tp.exe --ajuda
```

Opções: `--tamanhos 1000,5000,10000,50000`, `--candidatos 5,10,20,30,50`, `--repeticoes N`, `--m M`,
`--semente S`, `--resultados ARQ`, `--calibracao ARQ`.

O arquivo de entrada tem inteiros separados por espaço ou quebra de linha. Se o primeiro número for
igual à quantidade dos que vêm depois, ele é tratado como o cabeçalho "N" (o programa avisa).

### Gráficos

```powershell
python scripts/graficos.py [benchmark.csv] [calibracao.csv] [pasta_saida]
```

| Arquivo | Mostra |
|---|---|
| `tempo_por_perfil` | tempo médio por tamanho, um painel por perfil, com desvio-padrão |
| `comparacoes_por_perfil` | comparações entre elementos |
| `movimentacoes_por_perfil` | escritas no vetor |
| `ganho_relativo` | tempo de cada otimização dividido pelo do tradicional (n maior) |
| `calibracao_m` | como o tempo varia com M e qual M foi escolhido |

Cada gráfico sai em PNG e em PDF (vetorial, bom para o LaTeX). Cores e marcadores são iguais em todos
os gráficos e distinguíveis por quem tem daltonismo.

## Decisões de projeto

**Pivô e particionamento.** Pivô = elemento central (`inicio + (fim - inicio) / 2`), levado para a última
posição, com particionamento de Lomuto (`<` estrito). Com pivô central, vetor ordenado ou inverso *não* é
o pior caso, por isso o pior caso é construído (abaixo).

**Pior caso (perfil `pior_caso`).** O tradicional fica quadrático se, em toda partição, o pivô for o menor
elemento do subvetor: uma parte vazia e outra com n−1 elementos ⇒ n(n−1)/2 comparações e profundidade n.
`gerar_entrada` monta essa entrada em O(n) simulando as trocas do algoritmo (`preencher_pior_caso`).
O teste automático confere exatamente n(n−1)/2 comparações e profundidade n. A versão (b) usa o mesmo
pivô e também sofre; a mediana de três (c) não foi projetada contra essa entrada e faz cerca de metade
das comparações (continua quadrática).

**Perfil `repetidos`.** 100 valores distintos sorteados. O Lomuto com `<` estrito manda os iguais ao pivô
para um lado só, então blocos de chaves iguais degradam: resultado a discutir no artigo.

**Escolha de M.** A calibração mede o híbrido (b) para cada candidato em entradas de calibração
(aleatório, repetidos, ordenado e inverso; n = 2000, 20000 e 100000; semente derivada diferente), sem o
pior caso e sem reaproveitar tamanhos e sementes do experimento final. Em cada caso usa-se o **menor
tempo entre as repetições**, que não é distorcido por travamentos isolados do sistema (uma média com um
único pico distorceu um dos casos). Cada caso é dividido pelo tempo do melhor M daquele caso, e
vence o M de menor média dessas razões. O mesmo M vale para (b) e (c). Quando dois valores ficam muito
próximos (ex.: 20 e 30), a diferença está dentro do ruído: mencione isso no artigo.

**Convenção das métricas** (igual nas três versões, detalhada em `src/metricas.h`): comparação = comparação
entre dois elementos do vetor (inclusive com o pivô e as da mediana de três); movimentação = escrita de
elemento no vetor (troca = 2; deslocamento do Insertion Sort = 1; colocar a chave = 1, só se ela mudou de
posição).

**Procedimento de medição** (`experimentos.c`):
- cada versão recebe uma cópia idêntica do mesmo vetor original;
- geração, cópia e validação ficam fora do cronômetro;
- uma execução com contadores (que também aquece o cache) e depois `--repeticoes` execuções cronometradas
  **sem** contadores, alternando as versões; o relatório traz média e desvio-padrão;
- toda ordenação é validada (ordenada e com os mesmos elementos). Falhas aparecem como `valido = 0`/`NAO`
  e o programa termina com código diferente de zero.

## Pilha (pior caso)

No pior caso a recursão tem profundidade próxima de n. No Windows a pilha padrão é de 1 MB, e n = 50 000
pode estourá-la; o `Makefile` já amplia a pilha para 256 MB. Em Linux/macOS use `ulimit -s unlimited` se
precisar. Se ainda houver estouro ou tempo excessivo, registre no artigo e repita com tamanhos menores
(`--tamanhos`), sem omitir o resultado.

## Ambiente para o artigo

O programa imprime compilador e arquitetura. Complete com processador, memória e sistema operacional:

```powershell
Get-CimInstance Win32_Processor | Select-Object Name, NumberOfCores
Get-CimInstance Win32_ComputerSystem | Select-Object TotalPhysicalMemory
```

Para os números finais, feche outros programas e use mais repetições (`--repeticoes 20` ou mais).

## Arquivos de resultado

`benchmark.csv`: `perfil,n,algoritmo,m,repeticoes,tempo_medio_ms,desvio_ms,comparacoes,movimentacoes,profundidade_max,valido`

`calibracao.csv`: `perfil,n,m,repeticoes,tempo_minimo_ms,tempo_medio_ms,desvio_ms`

A mesma semente reproduz exatamente as mesmas entradas e contagens (o gerador é próprio, não usa o
`rand()` da plataforma). Os tempos variam um pouco entre execuções.

## Mapa enunciado → código

| Enunciado | Onde |
|---|---|
| 3 versões, mesma política (a)=(b), validação | `src/ordenacao.c`, `src/validacao.c`, `tests/` |
| 4.1 perfis a–e, tamanhos, calibração de M | `src/entradas.c`, `src/experimentos.c` (`calibrar_limiar`) |
| 4.2 tempo, comparações, trocas, ≥ 5 repetições, cópias idênticas | `src/experimentos.c`, `src/metricas.h` |
| Tabelas e gráficos | tabelas no terminal e CSV; `scripts/graficos.py` |
| 6 reprodutibilidade (README, gerador, dados) | este arquivo, `src/entradas.c`, `dados/`, CSVs |
| 7 defesa: executar, demonstrar, massa do professor | menu opções 3 e 5; modos `demo` e `arquivo` |
