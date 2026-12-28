# `alteruphono 2.0.0` Manuscript (MDPI *Languages*)

This directory contains the publication manuscript draft for `alteruphono` 2.0.0,
targeted at MDPI *Languages* (author-year citations, matching the companion
`merkmal` manuscript).

## Files

- [`manuscript.md`](manuscript.md) — Full manuscript draft (Abstract,
  Sections 1–5, Back Matter, Appendix A, References).
- [`references.bib`](references.bib) — Complete BibTeX bibliography with DOIs.

## Reproducing Numerical Results

All benchmark, cross-family validation, and rule-diagnostic tables in
Section 4 can be regenerated from the repository root:

```sh
python3 bench/paper_eval.py --json
python3 bench/paper_eval.py --markdown
python3 bench/paper_eval.py --latex
```

## Exporting to MDPI Word or LaTeX (Pandoc)

To convert `manuscript.md` to a `.docx` file ready for pasting into the MDPI
*Languages* Word template (or to LaTeX):

```sh
pandoc paper/manuscript.md \
  --from markdown+tex_math_dollars \
  --bibliography paper/references.bib \
  --citeproc \
  -o alteruphono-draft.docx
```

For LaTeX export:

```sh
pandoc paper/manuscript.md \
  --from markdown+tex_math_dollars \
  --natbib \
  --bibliography paper/references.bib \
  -o alteruphono-draft.tex
```
