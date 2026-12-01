# Artigo (template SBC)

## Arquivos

| Arquivo | O que é |
|---|---|
| `artigo.tex` | texto do artigo, no template da SBC |
| `referencias.bib` | referências (Hoare, Sedgewick, Bentley e McIlroy, Musser, Cormen et al.) |
| `tabela_calibracao.tex`, `tabela_resultados.tex`, `tabela_pior_caso.tex` | tabelas já prontas |
| `figuras/` | figuras já prontas, em PDF e PNG |

## Compilar no Overleaf

1. Abra o template da SBC no Overleaf (ele traz `sbc-template.sty` e `sbc.bst`).
2. Envie para o projeto, do jeito que estão: `artigo.tex`, `referencias.bib`, os três `tabela_*.tex` e a
   pasta `figuras/`. Não precisa gerar nada.
3. Use `artigo.tex` como arquivo principal. Compilador: pdfLaTeX.

Os arquivos `sbc-template.sty` e `sbc.bst` não estão nesta pasta. Eles vêm com o template.

## O que você precisa preencher

No `artigo.tex`, procure os colchetes `[ ... ]`:

- nome da instituição, cidade e estado;
- e-mail do autor;
- link do repositório no GitHub (seção Metodologia, subseção Ambiente).

O trabalho é em dupla. Se o segundo integrante for coautor, acrescente o nome em `\author{...}`
(`\and`), conforme o template.

## Antes de entregar

- Conferir se o texto, sem as referências, tem de 5 a 8 páginas. Se passar de 8, tire um dos itens:
  a figura `ganho_relativo.pdf` ou a Tabela 3. Se sobrar espaço, dá para incluir de volta as figuras
  `comparacoes_por_perfil.pdf` e `calibracao_m.pdf`, que já estão em `figuras/`.
