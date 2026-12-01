#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
Gera as tabelas do artigo (em LaTeX) a partir dos CSVs do programa em C.

Uso:
    python scripts/tabelas_latex.py [benchmark.csv] [calibracao.csv] [pasta_saida]

Sem argumentos usa benchmark.csv, calibracao.csv e a pasta "artigo".
Arquivos gerados (para usar com \\input no artigo):
    tabela_calibracao.tex   pontuacao de cada valor de M
    tabela_resultados.tex   tempo, comparacoes e movimentacoes no maior n
    tabela_pior_caso.tex    pior caso para todos os tamanhos
"""
import csv
import os
import sys
from collections import defaultdict

ALGORITMOS = ["tradicional", "hibrido", "hibrido_mediana3"]
NOMES_ALGORITMOS = {
    "tradicional": "Tradicional",
    "hibrido": "Híbrido",
    "hibrido_mediana3": "Híbrido com mediana",
}
PERFIS = ["aleatorio", "ordenado", "inverso", "repetidos", "pior_caso"]
NOMES_PERFIS = {
    "aleatorio": "Aleatório",
    "ordenado": "Ordenado",
    "inverso": "Inverso",
    "repetidos": "Repetidos",
    "pior_caso": "Pior caso",
}


# ---- Formatacao de numeros em portugues ---------------------------------------

def inteiro(valor):
    """1249975000 -> '1.249.975.000'."""
    return f"{int(round(valor)):,}".replace(",", ".")


def decimal(valor, casas):
    return f"{valor:.{casas}f}".replace(".", ",")


def casas_do_tempo(valor):
    """Mais casas decimais para tempos pequenos."""
    if valor >= 100:
        return 1
    if valor >= 1:
        return 2
    return 3


def tempo(valor):
    return decimal(valor, casas_do_tempo(valor))


def tempo_com_desvio(media, desvio):
    """Media e desvio com o mesmo numero de casas (as da media)."""
    casas = casas_do_tempo(media)
    return f"{decimal(media, casas)} $\\pm$ {decimal(desvio, casas)}"


# ---- Leitura ------------------------------------------------------------------

def ler_benchmark(caminho):
    dados = {}
    with open(caminho, newline="", encoding="utf-8") as arquivo:
        for r in csv.DictReader(arquivo):
            dados[(r["perfil"], int(r["n"]), r["algoritmo"])] = {
                "tempo": float(r["tempo_medio_ms"]),
                "desvio": float(r["desvio_ms"]),
                "comparacoes": float(r["comparacoes"]),
                "movimentacoes": float(r["movimentacoes"]),
                "profundidade": int(r["profundidade_max"]),
                "repeticoes": int(r["repeticoes"]),
            }
    return dados


def ler_calibracao(caminho):
    casos = defaultdict(dict)
    with open(caminho, newline="", encoding="utf-8") as arquivo:
        for r in csv.DictReader(arquivo):
            casos[(r["perfil"], int(r["n"]))][int(r["m"])] = float(r["tempo_minimo_ms"])
    return casos


def gravar(pasta, nome, texto):
    with open(os.path.join(pasta, nome), "w", encoding="utf-8", newline="\n") as arquivo:
        arquivo.write(texto)
    print(f"  {nome}")


# ---- Tabelas ------------------------------------------------------------------

def tabela_calibracao(casos, pasta):
    """Pontuacao de cada M: media do tempo relativo ao melhor M de cada caso."""
    valores_m = sorted({m for t in casos.values() for m in t})
    pontuacao = {m: 0.0 for m in valores_m}
    for tempos in casos.values():
        melhor = min(tempos.values())
        for m in valores_m:
            pontuacao[m] += tempos[m] / melhor
    for m in valores_m:
        pontuacao[m] /= len(casos)
    escolhido = min(valores_m, key=lambda m: pontuacao[m])

    linhas = [
        "\\begin{table}[ht]",
        "\\centering",
        "\\caption{Pontuação de cada valor de M na calibração (1,000 é o ideal)}",
        "\\label{tab:calibracao}",
        "\\small",
        "\\begin{tabular}{l" + "c" * len(valores_m) + "}",
        "\\hline",
        "M & " + " & ".join(str(m) for m in valores_m) + " \\\\",
        "\\hline",
        "Pontuação & " + " & ".join(
            ("\\textbf{" + decimal(pontuacao[m], 3) + "}") if m == escolhido
            else decimal(pontuacao[m], 3) for m in valores_m) + " \\\\",
        "\\hline",
        "\\end{tabular}",
        "\\end{table}",
        "",
    ]
    gravar(pasta, "tabela_calibracao.tex", "\n".join(linhas))


def tabela_resultados(dados, pasta):
    """Resultados no maior tamanho: tempo, comparacoes, movimentacoes e profundidade."""
    n = max(chave[1] for chave in dados)
    repeticoes = next(iter(dados.values()))["repeticoes"]

    linhas = [
        "\\begin{table}[ht]",
        "\\centering",
        f"\\caption{{Resultados para $n = {inteiro(n)}$ (tempo: média $\\pm$ desvio-padrão de "
        f"{repeticoes} repetições; Prof.: profundidade máxima da recursão)}}",
        "\\label{tab:resultados}",
        "\\footnotesize",
        "\\begin{tabular}{llrrrr}",
        "\\hline",
        "Perfil & Versão & Tempo (ms) & Comparações & Movimentações & Prof. \\\\",
        "\\hline",
    ]
    for perfil in PERFIS:
        for i, algoritmo in enumerate(ALGORITMOS):
            d = dados[(perfil, n, algoritmo)]
            rotulo_perfil = NOMES_PERFIS[perfil] if i == 0 else ""
            linhas.append(
                f"{rotulo_perfil} & {NOMES_ALGORITMOS[algoritmo]} & "
                f"{tempo_com_desvio(d['tempo'], d['desvio'])} & "
                f"{inteiro(d['comparacoes'])} & {inteiro(d['movimentacoes'])} & "
                f"{inteiro(d['profundidade'])} \\\\"
            )
        linhas.append("\\hline")
    linhas += ["\\end{tabular}", "\\end{table}", ""]
    gravar(pasta, "tabela_resultados.tex", "\n".join(linhas))


def tabela_pior_caso(dados, pasta):
    """Pior caso em todos os tamanhos: comparacoes e tempo das tres versoes."""
    tamanhos = sorted({chave[1] for chave in dados if chave[0] == "pior_caso"})

    linhas = [
        "\\begin{table}[ht]",
        "\\centering",
        "\\caption{Pior caso do Quicksort tradicional: comparações e tempo médio (ms)}",
        "\\label{tab:piorcaso}",
        "\\footnotesize",
        "\\begin{tabular}{rrrrrrr}",
        "\\hline",
        " & \\multicolumn{3}{c}{Comparações} & \\multicolumn{3}{c}{Tempo (ms)} \\\\",
        "$n$ & Trad. & Híb. & Mediana & Trad. & Híb. & Mediana \\\\",
        "\\hline",
    ]
    for n in tamanhos:
        d = [dados[("pior_caso", n, a)] for a in ALGORITMOS]
        linhas.append(
            f"{inteiro(n)} & " + " & ".join(inteiro(x["comparacoes"]) for x in d) + " & "
            + " & ".join(tempo(x["tempo"]) for x in d) + " \\\\"
        )
    linhas += ["\\hline", "\\end{tabular}", "\\end{table}", ""]
    gravar(pasta, "tabela_pior_caso.tex", "\n".join(linhas))


def escolher_padrao(nome):
    """Usa o CSV da pasta atual (execucao nova); se nao existir, o de resultados/."""
    if os.path.exists(nome):
        return nome
    return os.path.join("resultados", nome)


def main():
    caminho_benchmark = sys.argv[1] if len(sys.argv) > 1 else escolher_padrao("benchmark.csv")
    caminho_calibracao = sys.argv[2] if len(sys.argv) > 2 else escolher_padrao("calibracao.csv")
    pasta = sys.argv[3] if len(sys.argv) > 3 else "artigo"

    os.makedirs(pasta, exist_ok=True)
    print(f"Gerando tabelas em '{pasta}':")
    dados = ler_benchmark(caminho_benchmark)
    tabela_calibracao(ler_calibracao(caminho_calibracao), pasta)
    tabela_resultados(dados, pasta)
    tabela_pior_caso(dados, pasta)
    return 0


if __name__ == "__main__":
    sys.exit(main())
