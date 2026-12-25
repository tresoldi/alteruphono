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

The histling casebook (`casebook/`, `tools/casebook_index.py`) checks
stated forms against local CLDF clones. That includes dataset
proto-forms, and so it read proto-forms as well as reflexes. Datasets
whose clones carry proto-language rows, with the casebook's count of
references to each:

| dataset | casebook references |
|---|---|
| abvd | 169 |
| utoaztecan | 47 |
| davletshinaztecan | 30 |
| transnewguineaorg | 25 |
| carvalhopurus | 21 |
| robinsonap | 19 |
| tuled | 13 |
| vanuatuvoices | 1 |

The casebook also drew on clones with no proto-language rows: bowernpny,
crossandean, grollemundbantu, chaconarawakan, wichmannmixezoquean,
gerarditupi, kraftchadic, sagartst, mcelhanonhuon and wold. Some of
these still name a proto-language in their forms. Whether any of them
are probatio families is for probatio to say.

The proto-language check used here was a crude one: a row in
`languages.csv` whose ID or name contains "proto". It is a lower bound.

## Read in full, with no proto-language row

- **beidazihui** (Beijing Daxue 1962, 18 Sinitic dialects and the
  Zhongyuan Yinyun of 1324): read in full by histling's Sinitic work
  (S0–S4), including its Middle Chinese positions. It has no
  proto-language row, so the rule above does not cover it. But if
  probatio ever scores a Sinitic family, this dataset is seen.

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
