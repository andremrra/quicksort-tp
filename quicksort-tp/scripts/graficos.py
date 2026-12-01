#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
Gera os graficos do experimento a partir dos CSVs do programa em C.

Uso:
    python scripts/graficos.py [benchmark.csv] [calibracao.csv] [pasta_de_saida] [--artigo]

Sem argumentos usa benchmark.csv, calibracao.csv e a pasta "graficos".
Cada grafico e salvo em PNG (para ver) e em PDF (vetorial, bom para o LaTeX).

Com --artigo as figuras saem menores e com fontes ajustadas para caber na
largura de uma pagina do artigo (sem titulo, pois o LaTeX poe a legenda).

Graficos gerados:
    tempo_por_perfil          tempo medio (com desvio-padrao) por tamanho
    comparacoes_por_perfil    comparacoes entre elementos por tamanho
    movimentacoes_por_perfil  movimentacoes (escritas no vetor) por tamanho
    ganho_relativo            tempo de cada otimizacao em relacao ao tradicional
    calibracao_m              como o tempo varia com o valor de M
"""
import csv
import os
import sys
from collections import defaultdict

import matplotlib

matplotlib.use("Agg")  # gera arquivos sem abrir janela
import matplotlib.pyplot as plt
from matplotlib.ticker import FuncFormatter, LogLocator, MultipleLocator, NullLocator

# ---- Nomes e cores (a mesma cor representa a mesma versao em todo grafico) ----

ALGORITMOS = ["tradicional", "hibrido", "hibrido_mediana3"]

NOMES_ALGORITMOS = {
    "tradicional": "Tradicional",
    "hibrido": "Híbrido (Insertion Sort)",
    "hibrido_mediana3": "Híbrido + mediana de três",
}

# cores que continuam distintas para quem tem daltonismo
CORES = {
    "tradicional": "#0072B2",       # azul
    "hibrido": "#E69F00",           # laranja
    "hibrido_mediana3": "#009E73",  # verde
}

MARCADORES = {"tradicional": "o", "hibrido": "s", "hibrido_mediana3": "^"}
TAMANHOS_MARCADOR = {"tradicional": 9, "hibrido": 7, "hibrido_mediana3": 5}

PERFIS = ["aleatorio", "ordenado", "inverso", "repetidos", "pior_caso"]

NOMES_PERFIS = {
    "aleatorio": "Aleatório",
    "ordenado": "Já ordenado",
    "inverso": "Ordem inversa",
    "repetidos": "Muitos repetidos",
    "pior_caso": "Pior caso do tradicional",
}

COR_TEXTO = "#222222"
COR_DESTAQUE = "#D55E00"

# True quando o script roda com --artigo (figuras menores, sem titulo)
ARTIGO = False


def configurar_estilo():
    """Estilo limpo: fundo branco, grade leve, sem bordas desnecessarias."""
    tamanho_fonte = 8 if ARTIGO else 10
    plt.rcParams.update({
        "figure.facecolor": "white",
        "axes.facecolor": "white",
        "axes.edgecolor": "#888888",
        "axes.spines.top": False,
        "axes.spines.right": False,
        "axes.grid": True,
        "axes.axisbelow": True,
        "grid.color": "#e6e6e6",
        "grid.linewidth": 0.8,
        "font.size": tamanho_fonte,
        "axes.titlesize": tamanho_fonte + 1,
        "axes.titleweight": "bold",
        "axes.labelsize": tamanho_fonte,
        "text.color": COR_TEXTO,
        "axes.labelcolor": COR_TEXTO,
        "xtick.color": "#444444",
        "ytick.color": "#444444",
        "legend.frameon": False,
    })


# ---- Formatacao de numeros em portugues -----------------------------------

def formatar_numero(valor, _posicao=None):
    """1000 -> '1 mil', 2500000 -> '2,5 mi', 0.1 -> '0,1'."""
    for limite, sufixo in ((1e9, " bi"), (1e6, " mi"), (1e3, " mil")):
        if valor >= limite:
            return f"{valor / limite:g}{sufixo}".replace(".", ",")
    return f"{valor:g}".replace(".", ",")


def formatar_decimal(valor, casas=2):
    return f"{valor:.{casas}f}".replace(".", ",")


# ---- Leitura dos CSVs -------------------------------------------------------

def ler_benchmark(caminho):
    """Le o CSV do experimento e devolve uma lista de dicionarios."""
    linhas = []
    with open(caminho, newline="", encoding="utf-8") as arquivo:
        for registro in csv.DictReader(arquivo):
            linhas.append({
                "perfil": registro["perfil"],
                "n": int(registro["n"]),
                "algoritmo": registro["algoritmo"],
                "tempo": float(registro["tempo_medio_ms"]),
                "desvio": float(registro["desvio_ms"]),
                "comparacoes": float(registro["comparacoes"]),
                "movimentacoes": float(registro["movimentacoes"]),
                "repeticoes": int(registro["repeticoes"]),
            })
    return linhas


def ler_calibracao(caminho):
    """Le o CSV da calibracao: {(perfil, n): {M: menor tempo em ms}}."""
    casos = defaultdict(dict)
    with open(caminho, newline="", encoding="utf-8") as arquivo:
        for registro in csv.DictReader(arquivo):
            chave = (registro["perfil"], int(registro["n"]))
            casos[chave][int(registro["m"])] = float(registro["tempo_minimo_ms"])
    return casos


def salvar(figura, pasta, nome):
    """Salva a figura em PNG e PDF."""
    for extensao in ("png", "pdf"):
        caminho = os.path.join(pasta, f"{nome}.{extensao}")
        figura.savefig(caminho, dpi=200)
    plt.close(figura)
    print(f"  {nome}.png / .pdf")


# ---- Graficos por perfil (tempo, comparacoes, movimentacoes) ----------------

def figura_por_perfil(linhas, coluna, rotulo_y, titulo, nota, nome, pasta, com_desvio=False):
    """Um painel por perfil, uma linha por versao, eixos logaritmicos."""
    tamanhos = sorted({l["n"] for l in linhas})
    escala = 0.6 if ARTIGO else 1.0   # reduz marcadores e linhas no artigo

    figura, eixos = plt.subplots(2, 3, figsize=(6.8, 4.9) if ARTIGO else (13, 7.8),
                                 layout="constrained")
    eixos = eixos.flatten()

    for i, perfil in enumerate(PERFIS):
        eixo = eixos[i]
        for algoritmo in ALGORITMOS:
            pontos = sorted(
                (l["n"], l[coluna], l["desvio"])
                for l in linhas
                if l["perfil"] == perfil and l["algoritmo"] == algoritmo and l[coluna] > 0
            )
            if not pontos:
                continue
            xs = [p[0] for p in pontos]
            ys = [p[1] for p in pontos]

            # barras de erro (so no tempo): desvio-padrao das repeticoes
            erro = None
            if com_desvio:
                erro = [[min(p[2], 0.9 * p[1]) for p in pontos], [p[2] for p in pontos]]

            eixo.errorbar(
                xs, ys, yerr=erro,
                color=CORES[algoritmo], marker=MARCADORES[algoritmo],
                markersize=TAMANHOS_MARCADOR[algoritmo] * escala, linewidth=2 * escala,
                capsize=3 * escala, elinewidth=1,
                zorder=10 - TAMANHOS_MARCADOR[algoritmo],  # menores por cima
                label=NOMES_ALGORITMOS[algoritmo],
            )

        eixo.set_title(NOMES_PERFIS[perfil], loc="left")
        eixo.set_xscale("log")
        eixo.set_yscale("log")
        eixo.set_xticks(tamanhos)
        if ARTIGO:  # rotulos curtos (em milhares) para nao encostarem uns nos outros
            eixo.xaxis.set_major_formatter(
                FuncFormatter(lambda v, _: f"{v / 1000:g}".replace(".", ",")))
        else:
            eixo.xaxis.set_major_formatter(FuncFormatter(formatar_numero))
        eixo.xaxis.set_minor_locator(NullLocator())
        eixo.yaxis.set_major_locator(LogLocator(base=10, subs=(1.0, 3.0), numticks=12))
        eixo.yaxis.set_major_formatter(FuncFormatter(formatar_numero))
        eixo.yaxis.set_minor_locator(NullLocator())

    # ultimo painel: legenda e como ler o grafico
    legenda = eixos[5]
    legenda.axis("off")
    manipuladores, rotulos = eixos[0].get_legend_handles_labels()
    legenda.legend(manipuladores, rotulos, loc="upper left", fontsize=8 if ARTIGO else 11,
                   title="Versão", title_fontproperties={"weight": "bold"})
    legenda.text(0.0, 0.40, nota, transform=legenda.transAxes,
                 fontsize=7 if ARTIGO else 9.5, va="top", ha="left", wrap=True,
                 color="#444444", linespacing=1.4)

    if not ARTIGO:  # no artigo o titulo fica na legenda da figura (LaTeX)
        figura.suptitle(titulo, fontsize=15, fontweight="bold")
    figura.supxlabel("Tamanho do vetor n (em milhares)" if ARTIGO else "Tamanho do vetor (n)")
    figura.supylabel(rotulo_y)
    salvar(figura, pasta, nome)


NOTA_ESCALA = (
    "Como ler: os dois eixos estão em escala\n"
    "logarítmica. Uma reta com inclinação 1\n"
    "indica crescimento proporcional a n;\n"
    "inclinação 2 indica crescimento\n"
    "proporcional a n² (pior caso)."
)


NOTA_ESCALA_CURTA = "Eixos em escala\nlogarítmica."


def figuras_por_perfil(linhas, pasta):
    repeticoes = max(l["repeticoes"] for l in linhas)
    nota = NOTA_ESCALA_CURTA if ARTIGO else NOTA_ESCALA
    figura_por_perfil(
        linhas, "tempo", "Tempo médio de ordenação (ms)",
        "Tempo de execução por perfil de entrada",
        nota + f"\n\nBarras: desvio-padrão\nde {repeticoes} repetições."
        if ARTIGO else nota + f"\n\nBarras: desvio-padrão de {repeticoes} repetições.",
        "tempo_por_perfil", pasta, com_desvio=True,
    )
    figura_por_perfil(
        linhas, "comparacoes", "Comparações entre elementos",
        "Número de comparações por perfil de entrada",
        nota + ("\n\nContagem exata." if ARTIGO
                else "\n\nContagem exata (não varia entre repetições)."),
        "comparacoes_por_perfil", pasta,
    )
    figura_por_perfil(
        linhas, "movimentacoes", "Movimentações (escritas no vetor)",
        "Número de movimentações por perfil de entrada",
        nota + ("\n\nTroca = 2 movimentações." if ARTIGO
                else "\n\nUma troca conta como 2 movimentações."),
        "movimentacoes_por_perfil", pasta,
    )


# ---- Ganho relativo ao tradicional -----------------------------------------

def figura_ganho_relativo(linhas, pasta):
    """Barras: tempo de cada otimizacao dividido pelo tempo do tradicional."""
    n_maximo = max(l["n"] for l in linhas)
    tempo = {(l["perfil"], l["algoritmo"]): l["tempo"] for l in linhas if l["n"] == n_maximo}

    figura, eixo = plt.subplots(figsize=(6.4, 3.4) if ARTIGO else (11, 6),
                                layout="constrained")
    largura = 0.36
    fonte_valor = 7 if ARTIGO else 9.5
    versoes = ["hibrido", "hibrido_mediana3"]

    for k, algoritmo in enumerate(versoes):
        posicoes, valores = [], []
        for i, perfil in enumerate(PERFIS):
            base = tempo.get((perfil, "tradicional"))
            atual = tempo.get((perfil, algoritmo))
            if base and atual:
                posicoes.append(i + (k - 0.5) * largura)
                valores.append(atual / base)

        barras = eixo.bar(posicoes, valores, largura, color=CORES[algoritmo],
                          label=NOMES_ALGORITMOS[algoritmo], zorder=3)
        for barra, valor in zip(barras, valores):
            eixo.text(barra.get_x() + barra.get_width() / 2, valor + 0.02,
                      f"{formatar_decimal(valor)}×", ha="center", va="bottom",
                      fontsize=fonte_valor, fontweight="bold")

    # linha de referencia: o proprio tradicional vale 1 (entra na legenda)
    eixo.axhline(1.0, color=CORES["tradicional"], linewidth=2, linestyle="--", zorder=4,
                 label="Tradicional = 1,0 (referência)")

    eixo.set_xticks(range(len(PERFIS)))
    eixo.set_xticklabels([NOMES_PERFIS[p].replace(" do tradicional", "\ndo tradicional")
                          for p in PERFIS])
    eixo.set_ylim(bottom=0)
    eixo.yaxis.set_major_locator(MultipleLocator(0.5 if ARTIGO else 0.2))  # passos "redondos"
    eixo.yaxis.set_major_formatter(FuncFormatter(lambda v, _: formatar_decimal(v, 1)))
    eixo.set_ylabel("Tempo relativo ao Quicksort tradicional")
    eixo.grid(axis="x", visible=False)
    eixo.set_ylim(top=max(eixo.get_ylim()[1], 1.0) * 1.12)  # espaco para a legenda
    eixo.legend(loc="upper left", ncol=3, fontsize=7 if ARTIGO else 10)

    if not ARTIGO:
        figura.suptitle(f"Quanto cada otimização muda o tempo (n = {formatar_numero(n_maximo)})",
                        fontsize=15, fontweight="bold")
        figura.text(0.5, -0.02, "Abaixo da linha tracejada = mais rápido que o tradicional; "
                    "acima = mais lento.", ha="center", fontsize=10, color="#444444")
    salvar(figura, pasta, "ganho_relativo")


# ---- Calibracao de M ---------------------------------------------------------

def figura_calibracao(casos, pasta):
    """Tempo relativo ao melhor M de cada caso; destaca o M escolhido."""
    valores_m = sorted({m for tempos in casos.values() for m in tempos})

    # tempo de cada M dividido pelo melhor tempo daquele caso
    relativos = []
    for tempos in casos.values():
        melhor = min(tempos.values())
        relativos.append([tempos[m] / melhor for m in valores_m])

    medias = [sum(caso[j] for caso in relativos) / len(relativos) for j in range(len(valores_m))]
    indice_melhor = min(range(len(medias)), key=lambda j: medias[j])

    figura, eixo = plt.subplots(figsize=(5.4, 3.3) if ARTIGO else (9, 5.6),
                                layout="constrained")
    pequeno = 8 if ARTIGO else 11   # fonte dos textos do grafico

    for i, caso in enumerate(relativos):
        eixo.plot(valores_m, caso, color="#c8c8c8", linewidth=1.3, zorder=1,
                  label="Cada caso (perfil × tamanho)" if i == 0 else None)

    eixo.plot(valores_m, medias, color=COR_DESTAQUE, linewidth=3, marker="o", markersize=9,
              zorder=3, label="Média de todos os casos")

    # valor da media acima de cada ponto (o M escolhido leva o destaque abaixo)
    escolhido = valores_m[indice_melhor]
    for j, (m, valor) in enumerate(zip(valores_m, medias)):
        if j != indice_melhor:
            eixo.annotate(formatar_decimal(valor) + "×", (m, valor), textcoords="offset points",
                          xytext=(0, 10), ha="center", fontsize=pequeno - 1.5,
                          color=COR_DESTAQUE, fontweight="bold")

    # circulo e texto no M escolhido
    eixo.scatter([escolhido], [medias[indice_melhor]], s=200 if ARTIGO else 420,
                 facecolors="none", edgecolors=COR_TEXTO, linewidths=2, zorder=4)
    eixo.annotate(f"M escolhido = {escolhido}\n({formatar_decimal(medias[indice_melhor])}×)",
                  (escolhido, medias[indice_melhor]), textcoords="offset points",
                  xytext=(0, 20 if ARTIGO else 26), ha="center", fontweight="bold",
                  fontsize=pequeno)

    eixo.axhline(1.0, color="#888888", linewidth=1, linestyle="--", zorder=2)
    eixo.set_xticks(valores_m)
    eixo.yaxis.set_major_formatter(FuncFormatter(lambda v, _: formatar_decimal(v, 1) + "×"))
    eixo.set_xlabel("Valor de M (subvetores menores que M usam Insertion Sort)")
    eixo.set_ylabel("Tempo relativo ao melhor M de cada caso\n(1,0× = o melhor)")
    eixo.set_ylim(0.9, max(max(max(c) for c in relativos), max(medias) + 0.3) * 1.05)
    eixo.legend(loc="upper right", fontsize=pequeno - 1 if ARTIGO else 10)

    if not ARTIGO:
        figura.suptitle("Calibração de M no Quicksort híbrido", fontsize=15, fontweight="bold")
    salvar(figura, pasta, "calibracao_m")


# ---- Programa principal ------------------------------------------------------

def escolher_padrao(nome):
    """Usa o CSV da pasta atual (execucao nova); se nao existir, o de resultados/."""
    if os.path.exists(nome):
        return nome
    return os.path.join("resultados", nome)


def main():
    global ARTIGO
    argumentos = [a for a in sys.argv[1:] if a != "--artigo"]
    ARTIGO = len(argumentos) != len(sys.argv) - 1

    caminho_benchmark = argumentos[0] if len(argumentos) > 0 else escolher_padrao("benchmark.csv")
    caminho_calibracao = argumentos[1] if len(argumentos) > 1 else escolher_padrao("calibracao.csv")
    pasta = argumentos[2] if len(argumentos) > 2 else "graficos"

    if not os.path.exists(caminho_benchmark):
        print(f"Arquivo '{caminho_benchmark}' nao encontrado. "
              "Rode antes o experimento completo.")
        return 1

    os.makedirs(pasta, exist_ok=True)
    configurar_estilo()

    print(f"Gerando graficos em '{pasta}':")
    linhas = ler_benchmark(caminho_benchmark)
    figuras_por_perfil(linhas, pasta)
    figura_ganho_relativo(linhas, pasta)

    if os.path.exists(caminho_calibracao):
        figura_calibracao(ler_calibracao(caminho_calibracao), pasta)
    else:
        print(f"  (sem '{caminho_calibracao}': grafico de calibracao ignorado)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
