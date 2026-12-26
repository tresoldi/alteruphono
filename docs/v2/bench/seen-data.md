# Seen data: Lexibank datasets with a proto-language that this work has read

probatio, the blinded benchmark, scores alteruphono's reconstructions on
Lexibank families with published proto-languages. A dataset whose
reflexes, or worse its proto-forms, have been read in developing or
checking alteruphono is no longer blind for that purpose. This register
lists every such dataset, so that probatio can mark it as seen.

**Rule (from 2026-12-24):** do not read the reflexes of a Lexibank
dataset that has a published proto-language without entering it here
first and telling probatio which one.

## Read for alteruphono's reconstruction work

| dataset | what was read | when | for |
|---|---|---|---|
| walworthpolynesian | reflexes only; proto-languages dropped as read | 2026-12-24 | long-forms diagnosis (method version 2) |
| yanglalo | reflexes only; proto-languages dropped as read | 2026-12-24 | long-forms diagnosis (method version 2) |
| walworthpolynesian, yanglalo | the same reflexes again, proto-languages dropped as read | 2026-12-24 | method version 3 diagnosis and its descriptive check (no new dataset) |
| walworthpolynesian, yanglalo | the same reflexes again, proto-languages dropped as read | 2026-12-25 | the empty-forms diagnosis and method version 4's descriptive check (no new dataset) |
| iecor | the Romance daughters; Latin read by the scorer | 2026-12-23 onward | the F2 Romance bench |

## Read by the histling casebook (forms, INCLUDING proto-forms)

The histling casebook (`casebook/cases/*.yaml`, `tools/casebook_index.py`)
checks stated forms against local CLDF clones. That includes dataset
proto-forms, and so it read proto-forms as well as reflexes.

*Reconciled 2026-12-26 against all 121 `casebook/cases/*.yaml` files.* The
earlier register (2026-12-24, `97c53dd`) omitted seven cited datasets,
under-reported `sagartst` as having no proto-language rows (7 reconstructed
forms are cited from it), and had slightly higher totals from an earlier
index query. Every dataset with `verification: dataset` citations in
`casebook/cases/*.yaml` (24 in all):

### Datasets with cited reconstructed forms (or proto-language rows in their CLDF clones)

| dataset | YAML form citations | cited reconstructed forms | cases |
|---|---:|---:|---:|
| abvd | 166 | 45 | 14 |
| utoaztecan | 45 | 3 | 5 |
| davletshinaztecan | 28 | 7 | 3 |
| transnewguineaorg | 24 | 0 (proto rows in clone) | 3 |
| carvalhopurus | 18 | 8 | 2 |
| robinsonap | 16 | 4 | 1 |
| tuled | 11 | 0 (proto rows in clone) | 2 |
| sagartst | 10 | 7 | 2 |

### Other datasets cited in `casebook/cases/*.yaml` (attested forms only)

| dataset | YAML form citations | cases | notes |
|---|---:|---:|---|
| iecor | 152 | 22 | also read for F2 Romance bench |
| northeuralex | 132 | 22 | also read in full for histling F1a/F1b |
| bowernpny | 113 | 12 | |
| wold | 107 | 15 | |
| crossandean | 67 | 6 | |
| grollemundbantu | 61 | 11 | |
| chaconarawakan | 35 | 3 | |
| wichmannmixezoquean | 25 | 3 | |
| gerarditupi | 24 | 2 | |
| kraftchadic | 22 | 3 | |
| hantganbangime | 19 | 2 | |
| bowerntasmanian | 13 | 1 | |
| kitchensemitic | 9 | 1 | |
| lundgrenomagoa | 8 | 1 | |
| chaconbaniwa | 1 | 1 | |
| mitterhoferbena | 1 | 1 | |

Additionally, the earlier local CLDF index (`release/inputs.md` in `histling`)
held clones of `vanuatuvoices` (1 index reference, 0 YAML citations),
`mcelhanonhuon` (0 YAML citations), and 13 further datasets not cited in YAML
(`allenbai`, `bodtkhobwa`, `dravlex`, `dunnaslian`, `lieberherrkhobwa`,
`liusinitic`, `nagarajakhasian`, `peirosaustroasiatic`, `sohartmannchin`,
`tppsr`, etc.). Any of those clones present in the authoring environment
should be treated conservatively as potentially exposed if considered for a
fresh held-out split.

The proto-language check used in `97c53dd` was a crude one (a row in
`languages.csv` whose ID or name contains "proto") and is a lower bound.

## Read in full, with no proto-language row

- **beidazihui** (Beijing Daxue 1962, 18 Sinitic dialects and the
  Zhongyuan Yinyun of 1324): read in full by histling's Sinitic work
  (S0–S4), including its Middle Chinese positions. It has no
  proto-language row, so the rule above does not cover it. But if
  probatio ever scores a Sinitic family, this dataset is seen. (Maintainer
  notified 2026-12-26 during the seen-data reconciliation.)

## probatio's reading of this register (its reply of 2026-12-24)

probatio set the register against its own families and reported:

- reconstruction held-out families: Aztecan (`davletshinaztecan`) and
  Purus (`carvalhopurus`), whose proto-forms the casebook read, were
  already spent on its side. They can never be a fresh held-out set for
  an alteruphono method;
- reconstruction development families: Polynesian (reflexes, and
  Austronesian proto-forms through `abvd`), Lalo (reflexes) and Sonoran
  (`lionnetyotonahua`, partly through `utoaztecan`) are seen; Tukanoan
  and Bizic are unseen, and probatio now reports every figure on those
  two alone as well;
- cognate-set task: Sino-Tibetan (`sagartst`) and Aztecan are in this
  register, so they could not be the held-out set if alteruphono, or a
  method built on it, were ever scored on cognacy.

probatio will exclude every dataset listed here when it picks a new
held-out set. So the register must be kept up to date.
