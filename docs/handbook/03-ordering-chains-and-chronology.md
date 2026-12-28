# Chapter 3: Rule Ordering, Chain Shifts, and Relative Chronology

Sound changes do not strike a language simultaneously; they unfold across
generations. Because an earlier change alters the phonological shapes inherited
by later speakers, **the chronological order of two sound laws often determines
the modern reflexes we observe** — and conversely, surviving contrasts and
alternations allow historical linguists to deduce **relative chronology** even
without written records (Hoenigswald 1960; Kiparsky 1968, 1971, 1973; Hock
1991; Campbell 2013; Ringe & Eska 2013).

A foundational caution before we begin (Saussure 1916): **synchronic rule
ordering** inside a speaker's grammar is *not* the same thing as **diachronic
chronology** across centuries. Historical sound changes often enter a language
in a chronological order that *leaves behind* synchronic alternations, but
later speakers can reanalyze, invert, or lose rules (Kiparsky 1968, 1971). In
AlteruPhono, a `Cascade` models **diachronic sequencing** — an idealized
succession of exceptionless Neogrammarian strata (Osthoff & Brugmann 1878;
contrast lexical diffusion in Chapter 5) — and `infer_chronology` tests which
pairwise precedences between those strata are forced by the cognate data.

---

## 3.1 Kiparsky's Four Rule Interactions

Given two diachronically ordered sound laws $A$ (earlier) and $B$ (later),
Kiparsky (1968, 1971, 1973) classified their interaction by asking whether $A$
creates or removes inputs for $B$ — or whether reversing them ($B < A$) would
have done so:

| Order $A < B$ | Mechanism | Surface Result | Diachronic Example |
|---|---|---|---|
| **Feeding** | Earlier $A$ creates new forms that later $B$ applies to | Transparent (maximizes $B$) | PTG `*ts > *s` ($A$) feeds `*s > h` ($B$) in Paraguayan Guaraní |
| **Bleeding** | Earlier $A$ removes forms that later $B$ would apply to | Transparent (minimizes $B$) | Early Gallo-Romance syncope ($A$: `*komete > *komte`) bleeds intervocalic voicing ($B$) |
| **Counterfeeding** | Later $B$ *would* feed earlier $A$, but runs too late | Opaque (unshifted outputs of $B$ survive) | Western Romance voicing ($A$) before degemination ($B$: `*koppa > *kopa`, not `*koba`); Hawaiian `k > ʔ` before `t > k` |
| **Counterbleeding** | Later $B$ *would* bleed earlier $A$, but runs too late | Opaque ($A$'s output survives after its trigger vanishes) | Classical Nahuatl `*t > tɬ / _ a` ($A$) before absolutive `*-a` apocope ($B$: `*aːta > *aːtɬa > aːtɬ`); Guaraní nasalization before final nasal loss |

Notice the conceptual divide between the first two rows and the last two.
**Feeding** and **bleeding** are surface-transparent (you can still read off
why $B$ did or did not apply). **Counterfeeding** and **counterbleeding**
create **phonological opacity** (Kiparsky 1973): forms that either *fail* to
undergo an earlier law despite meeting its description on the surface, or
*display* a new phoneme whose conditioning trigger has disappeared (a
Hoenigswaldian **secondary split**, Hoenigswald 1960). Kiparsky's classic
diachronic thesis was that speakers tend to innovate toward transparency
(reordering opaque derivations into feeding or bleeding orders, or simplifying
rules), though rich interactions — including mutual bleeding and Duke-of-York
(`A > B > A`) shifts — also occur in natural language history.

### Counterfeeding and Bleeding in Western and Gallo-Romance

Two classic Romance histories illustrate counterfeeding and bleeding directly
(Pope 1934; Richter 1934; Martinet 1952; Penny 2002; Alkire & Rosen 2010):

1. **Counterfeeding (Proto-Western Romance voicing before degemination):**
   Intervocalic voiceless stops voiced (`*kupa < Lat. cūpa > *kuba`, Spanish
   *cuba* 'cask'; `*wita < Lat. vīta > *wida`, Spanish *vida* 'life'), and
   **only afterward** did geminate stops simplify (`*koppa < Lat. cuppa` after
   `*ŭ > *o`, yielding `*kopa`, Spanish *copa* 'cup'; `*ɡotta < Lat. gutta >
   *ɡota`, Spanish *gota* 'drop'). Reversing the order turns counterfeeding
   into feeding, falsely producing `*koba` and `*ɡoda`. *(Martinet 1952
   analyzed Western Romance degemination, voicing, and spirantization as an
   integrated consonantal chain shift; cf. §3.2.)*
2. **Bleeding (early Gallo-Romance syncope before voicing):** In Gallo-Romance,
   unstressed medial vowels syncopated in **multiple chronological waves**
   (Pope 1934; Richter 1934). An *early* wave deleted the post-tonic vowel of
   proparoxytones like `*komete` (`< Lat. cŏmĭtem` after `*ĭ > *e`) → `*komte`
   (French *comte* 'count', contrasting with Spanish *conde*, where voicing
   preceded syncope), placing `t` after `m` and **bleeding** intervocalic
   voicing. A *later* syncope wave occurred *after* voicing (counterbleeding:
   Lat. *cŭbĭtum* > `*kobedo` > French *coude* 'elbow'). *(Note: the schematic
   syncope rule below isolates the early `*komete` wave; French `vie < *wita`
   also underwent later `*w > v` and `*d > ð > ∅`.)*

```python
from alteruphono.derivation import Cascade

# 1. Counterfeeding: voicing before degemination keeps *koppa -> *kopa voiceless
wr_hist = (
    Cascade("Western Romance (historical: voicing < degemination)")
    .add("C[+stop,+voiceless] > @1[-voiceless,+voiced] / V _ V", id="voicing")
    .add("C @1 > @1 / V _ V", id="degemination")
)
wr_rev = (
    Cascade("Reversed (degemination < voicing -> false voicing)")
    .add("C @1 > @1 / V _ V", id="degemination")
    .add("C[+stop,+voiceless] > @1[-voiceless,+voiced] / V _ V", id="voicing")
)
for form in ("k u p a", "k o p p a", "w i t a", "ɡ o t t a"):
    h = " ".join(wr_hist.derive(form).output)
    r = " ".join(wr_rev.derive(form).output)
    print(f"*{form} | voicing<degem: *{h} | degem<voicing: *{r}")
# => *k u p a | voicing<degem: *k u b a | degem<voicing: *k u b a
# => *k o p p a | voicing<degem: *k o p a | degem<voicing: *k o b a
# => *w i t a | voicing<degem: *w i d a | degem<voicing: *w i d a
# => *ɡ o t t a | voicing<degem: *ɡ o t a | degem<voicing: *ɡ o d a

# 2. Bleeding: schematic early Gallo-Romance syncope destroys V _ V in *komete
gallo = (
    Cascade("Gallo-Romance (early syncope bleeds voicing)")
    .add("e > :null: / V m _ t V", id="early-syncope")
    .add("C[+stop,+voiceless] > @1[-voiceless,+voiced] / V _ V", id="voicing")
)
for form in ("k o m e t e", "w i t a"):
    print(f"*{form} -> *{' '.join(gallo.derive(form).output)}")
# => *k o m e t e -> *k o m t e
# => *w i t a -> *w i d a
```

---

## 3.2 Pull Chains, Push Chains, and Simultaneous Laws (`;`)

When several changes sweep through a phonological subsystem without collapsing
lexical contrasts, historical linguists speak of a **chain shift** (Martinet
1952, 1955; Labov 1994; Gordon 2013). Martinet explained chain shifts through
**structural economy** (*économie*), **functional load**, and **margin of
security**: phonemes maintain perceptual separation in acoustic space, so when
one segment moves, neighbors either fill the vacated space or move out of the
way:

- **Pull chain (drag chain):** One phoneme vacates a slot first (`*k > ʔ`),
  creating an empty slot into which a neighbor later shifts (`*t > k`). Because
  the second shift occurs *after* the first has finished, a pull chain is a
  **counterfeeding** ordering of sequential laws.
- **Push chain:** One phoneme encroaches on a neighbor's acoustic territory,
  causing the neighbor to shift away in tandem so contrast survives (cf.
  Labov's 1994 vowel-shifting principles and studies of near-mergers). A naive
  sequential cascade (`ɛː > eː` followed by `eː > iː`) **cannot** express a
  push chain: the first law merges old `*ɛː` into `eː`, and the second law
  sweeps both into `iː`.

In AlteruPhono, rules separated by a semicolon (`;`) inside a single `Law` form
a **simultaneous law**: every sub-rule reads the *same* unchanged input, and at
each position the **first matching sub-rule in written order** rewrites and
advances past its focus. A simultaneous law is a **formal macro-approximation**
of a coordinated, contrast-preserving push chain — not a claim that speakers
jumped instantaneously in one generation, since real push chains unfold
gradually while maintaining phonetic separation (Labov 1994).

Consider the early stages of English front long-vowel raising (before the later
Standard English *meet–meat* merger collapsed `/eː/` and `/iː/`): Middle
English *meat* (`*m ɛː t`) raised toward `eː` while *meet* (`*m eː t`) raised
to `iː`:

```text
ɛː > eː ; eː > iː        (simultaneous push-chain macro)
```

```python
from alteruphono.derivation import Cascade

seq_chain = Cascade("Sequential (immediate merger)").add("ɛː > eː").add("eː > iː")
push_chain = Cascade("Simultaneous push chain").add("ɛː > eː ; eː > iː")

for form in ("m ɛː t", "m eː t"):
    s = " ".join(seq_chain.derive(form).output)
    p = " ".join(push_chain.derive(form).output)
    print(f"*{form} | sequential: {s} | simultaneous: {p}")
# => *m ɛː t | sequential: m iː t | simultaneous: m eː t
# => *m eː t | sequential: m iː t | simultaneous: m iː t
```

*(Technical note: Because sub-rules are evaluated in written order at each
position, overlapping sub-rules inside a `;` law carry an implicit priority —
e.g., `k a > tʃ a ; k > ʔ` puts the longer match first. Multi-segment parallel
sets such as `{p t|k t} > {t t|t t}` are also expanded internally into `;`
laws. Both Block 1 and Block 2 above run identically in AlteruPhono's C99
WebAssembly adapter.)*

---

## 3.3 Proving Relative Chronology Automatically (`infer_chronology`)

Given a cascade of $n$ sound laws and a table of proto-form / attested-reflex
pairs, which chronological precedences are **forced by the data** and which are
**chronologically undetermined**?

AlteruPhono's `infer_chronology` (from `alteruphono.chronology`; C99/Python
analytics) tests this systematically:

1. Up to `max_exhaustive=8` laws (all $n! \le 40{,}320$ permutations), it
   evaluates **every possible linear ordering** of the laws.
2. For each pair of laws $(L_i, L_j)$, it compares the best regular-set score
   achieved with $L_i$ before $L_j$ against the best score with $L_j$ before
   $L_i$:
   - If every optimal ordering places $L_i$ before $L_j$, the precedence
     $L_i < L_j$ is **`established`**, with `margin` = sets lost by forcing the
     best reverse order (`len(support) - len(against)`), and per-set interaction
     classifications (`p.interactions`).
   - Otherwise, the pair is **`undetermined`** — the cognate data cannot date
     $L_i$ relative to $L_j$.

### Case A: Counterbleeding in Classical Nahuatl Absolutive Nouns

One of the cleanest Mesoamerican proofs of **counterbleeding opacity** (and a
classic Hoenigswaldian secondary split) comes from **Proto-Aztecan → Classical
Nahuatl** (Uto-Aztecan; Whorf 1937; Campbell & Langacker 1978; Kaufman 1981;
Dakin 1982; Manaster Ramer 1996; Launey 2011 for Classical Nahuatl grammar;
Karttunen 1983 for vowel length).

Under **Whorf's Law** (Whorf 1937), Proto-Aztecan `*t` lateralized to the
voiceless alveolar lateral affricate `tɬ` before `*a` (`*t > tɬ / _ a`, with
Manaster Ramer 1996 arguing for additional conditioning before `*ɨ`). Whereas
Whorf originally thought lateralization was confined to Central Nahuan,
**Campbell & Langacker (1978)** showed that `*t > tɬ` was a **Proto-Aztecan /
Proto-Nahuan** innovation — and that non-`tɬ` varieties like Pochutec
(absolutive `-t`) and Pipil (`-t` / `-ti`) later delateralized `*tɬ > t`.

Now look at the Classical Nahuatl **absolutive singular suffix** on vowel-final
nouns: *ātl* `[ˈaːtɬ]` 'water' (`< *aː-ta`), *cuahuitl* `[ˈkʷawitɬ]` 'tree,
wood' (`< *kʷawi-ta`), *tōtōtl* `[toːˈtoːtɬ]` 'bird' (`< *toːtoː-ta`), and
*coyōtl* `[koˈjoːtɬ]` 'coyote' (`< *kojoː-ta`). *(Stems like `tlācatl`
`[ˈtɬaːkatɬ] < *taːka-ta`, `metlatl` `[ˈmetɬatɬ] < *məta-ta`, and `petlatl`
`[ˈpetɬatɬ] < *pəta-ta` also show stem-internal lateralization; after
consonant-final stems such as `tlantli` `[ˈtɬantɬi]` 'tooth', the absolutive
retained a final vowel as `-tɬi`.)*

Why does `-tɬ` stand word-finally with no following `a`? Because **Whorf's Law**
(`t > tɬ / _ a`) operated **before** post-vocalic absolutive `*-a` apocopated
(`a > :null: / V t|tɬ _ #`). Running `infer_chronology` on those two sound laws
proves `lateralization < abs-apocope` and lets us inspect the exact
counterfactual reflex predicted if the order is reversed:

```python
from collections import Counter
from alteruphono.chronology import infer_chronology
from alteruphono.derivation import Cascade, Law

nahuatl = Cascade(
    "Proto-Aztecan -> Classical Nahuatl (absolutive)",
    [
        Law("t > tɬ / _ a", id="lateralization", source="Whorf 1937; Campbell & Langacker 1978"),
        Law("a > :null: / V t|tɬ _ #", id="abs-apocope", source="Kaufman 1981"),
    ],
)
protos = {
    "water": "aː t a",
    "tree": "kʷ a w i t a",
    "bird": "t oː t oː t a",
    "coyote": "k o j oː t a",
}
reflexes = {
    "water": "aː tɬ",
    "tree": "kʷ a w i tɬ",
    "bird": "t oː t oː tɬ",
    "coyote": "k o j oː tɬ",
}

chron = infer_chronology(nahuatl, protos, reflexes)
print(f"best={chron.best_score}/{chron.total}, optimal={chron.optimal_orders}/{chron.orders_evaluated}")
for p in chron.established():
    counts = dict(Counter(k for _, ks in p.interactions for k in ks))
    print(f"{p.earlier} < {p.later} (margin={p.margin}, {counts})")

# Inspect the counterfactual reflex under the reversed (bleeding) order:
reversed_nah = Cascade("Reversed", [nahuatl.laws[1], nahuatl.laws[0]])
print("reversed *aːta ->", " ".join(reversed_nah.derive("aː t a").output))
# => best=4/4, optimal=1/2
# => lateralization < abs-apocope (margin=4, {'counterbleeding': 4})
# => reversed *aːta -> aː t
```

Notice the methodological lesson embedded in `t|tɬ` inside `abs-apocope`: had
we written apocope solely after `tɬ`, it could not fire in the reversed order
and would hide the counterfactual bleeding test (`*aːta → *aːt`). Conversely,
writing a general apocope rule without phonological or morphological
restrictions would falsely delete final `-a` in forms like locative `-tɬaʔ` or
long `-aː`. Automated chronology always tests **your explicit formulation**,
not raw nature.

### Case B: Unpacking Proto-Tupí-Guaraní → Paraguayan Guaraní

In Chapter 1, we noted the scholarly debate over Proto-Tupí-Guaraní affricates
(Rodrigues 1984/1985; Jensen 1998; Carvalho 2022 reconstructing two affricates
`*c/*ts` and `*č/*tʃ`, versus Lemle 1971 and Schleicher 1998 reconstructing
one). Under the two-affricate model — where PTG lacked a separate `*s` phoneme
and Tupinambá `s` vs. Paraguayan Guaraní `h` points to an intermediate stage
`*ts > *s > h` — unpack `*ts > h` into `ts > s` and `s > h` alongside
`*tʃ > s` and Chapter 2's final-nasal subsystem (`nasalize` and `nasal-loss`,
isolating coda nasalization from regressive nasal harmony and final stress so
`*pɨtun` prints `p ɨ t ũ` rather than `[pɨ̃ˈtũ]` and `*meʔeŋ` prints `m e ʔ ẽ`
rather than `[mẽˈʔẽ]`).

*(Morphological precision: In our five-word table below, `*tso > ho` 'go' is
monomorphemic, while `*ts-oʔo > h-oʔo` is explicitly glossed `'3sg-flesh'` —
the Class II 3rd-person relational form contrasting with absolute `toʔo`,
relational `roʔo`, and lexicalized `soʔo` 'meat, game'.)*

```python
from collections import Counter
from alteruphono.chronology import infer_chronology
from alteruphono.derivation import Cascade, Law

ptg = Cascade(
    "PTG -> Paraguayan Guarani (unpacked)",
    [
        Law("ts > s", id="ts-deaffric", source="Rodrigues 1984/1985"),
        Law("s > h", id="s-debucc", source="Rodrigues 1984/1985"),
        Law("tʃ > s", id="tf-front", source="Carvalho 2022"),
        Law("V > @1[+nasalized] / _ C[+nasal] #", id="nasalize"),
        Law("C[+nasal] > :null: / _ #", id="nasal-loss"),
    ],
)
protos = {
    "go": "ts o",
    "3sg_flesh": "ts o ʔ o",
    "mother": "tʃ ɨ",
    "night": "p ɨ t u n",
    "give": "m e ʔ e ŋ",
}
reflexes = {
    "go": "h o",
    "3sg_flesh": "h o ʔ o",
    "mother": "s ɨ",
    "night": "p ɨ t ũ",
    "give": "m e ʔ ẽ",
}

chron = infer_chronology(ptg, protos, reflexes)
undet = sum(p.status == "undetermined" for p in chron.precedences)
print(f"best={chron.best_score}/{chron.total}, optimal={chron.optimal_orders}/{chron.orders_evaluated}")
for p in chron.established():
    counts = dict(Counter(k for _, ks in p.interactions for k in ks))
    print(f"{p.earlier} < {p.later} (margin={p.margin}, {counts})")
print(f"undetermined pairs: {undet}")
# => best=5/5, optimal=10/120
# => ts-deaffric < s-debucc (margin=2, {'feeding': 2})
# => ts-deaffric < tf-front (margin=1, {})
# => s-debucc < tf-front (margin=1, {'counterfeeding': 1})
# => nasalize < nasal-loss (margin=2, {'counterbleeding': 2})
# => undetermined pairs: 6
```

Visually, `infer_chronology` has recovered a **partial order** consisting of
two completely independent chronological chains:

```text
  Sibilant chain:       ts-deaffric ──(feeding)──▶ s-debucc ──(counterfeeding)──▶ tf-front

  Nasal-coda chain:     nasalize ──(counterbleeding)──▶ nasal-loss
```

Because no cognate links the two chains, any interleaving that preserves both
arrows achieves 5/5 — giving exactly $\binom{5}{2} = 10$ optimal linear
orderings out of $5! = 120$ permutations, and 6 undetermined cross-chain pairs!
Notice also why `ts-deaffric < tf-front` has `margin=1` yet `{}` for direct
interactions: `ts-deaffric` and `tf-front` never touch the same segment in
`mother` (`*tʃɨ`), but placing `tf-front` before `ts-deaffric` forces either
`tf-front < s-debucc` (breaking `mother` → `*hɨ`) or `s-debucc < ts-deaffric`
(breaking `go`, `3sg_flesh`). It is **transitively entailed**.

### Case C: Proto-Polynesian → Hawaiian Counterfeeding Chain Shift

The classic Oceanic counterfeeding chain shift from **Proto-Polynesian (PPN) to
Hawaiian** (Biggs 1978; Marck 2000; Greenhill & Clark / POLLEX; Campbell 2013)
illustrates how much of a real historical phonology remains chronologically
underdetermined. In Hawaiian (where orthography writes `ʻ` *ʻokina* for IPA
`ʔ`), PPN `*k > ʔ` had to finish **before** PPN `*t > k` (after PPN `*ʔ` had
already been lost, `*ʔ > ∅` — an earlier counterfeeding step!). Alongside this
chain, PPN `*ŋ > n`, `*f, *s > h` (after PPN `*h` was lost in
Proto-Nuclear-Polynesian), and `*r > l` (merging with retained PPN `*l` already
in Proto-Nuclear-Polynesian):

| Gloss | Proto-Polynesian (POLLEX) | Hawaiian (IPA / Spelling) | Witnessed Laws |
|---|---|---|---|
| 'eat' | `*kai` | `ʔai` (*ʻai*) | `k > ʔ` |
| 'louse' | `*kutu` | `ʔuku` (*ʻuku*) | `k > ʔ` **before** `t > k` |
| 'eye' | `*mata` | `maka` (*maka*) | `t > k` (counterfeeds `k > ʔ`) |
| 'person' | `*taŋata` | `kanaka` (*kanaka*) | `t > k`, `ŋ > n` |
| 'house' | `*fale` | `hale` (*hale*) | `f > h` (`*l` retained) |
| 'wrong, err' | `*sala` | `hala` (*hala*) | `s > h` (`*l` retained) |
| 'sky' | `*laŋi` | `lani` (*lani*) | `ŋ > n` (`*l` retained) |
| 'two' | `*rua` | `lua` (*lua*) | `r > l` (cf. Tongan *ua* `< *r > ∅`) |
| 'hear, news' | `*roŋo` | `lono` (*lono*) | `r > l`, `ŋ > n` (cf. Tongan *ongo* `< *r > ∅`) |

*(Comparative precision: Note that PPN `*fale`, `*sala`, `*laŋi`, and `*lima`
'five' reconstruct with **`*l`** — not `*r`, which was a later Eastern
Polynesian/Māori shift `*l > r`! Genuine PPN `*r > l` is witnessed by `*rua >
lua` and `*roŋo > lono`, where Tongan deletes `*r > ∅` while keeping `*l`.)*

```python
from collections import Counter
from alteruphono.chronology import infer_chronology
from alteruphono.derivation import Cascade, Law

hawaiian = Cascade(
    "PPN -> Hawaiian",
    [
        Law("k > ʔ", id="k-glottal"),
        Law("t > k", id="t-velar"),
        Law("ŋ > n", id="ng-merge"),
        Law("f|s > h", id="fs-debucc"),
        Law("r > l", id="r-lateral"),
    ],
)
protos = {
    "eat": "k a i", "person": "t a ŋ a t a", "house": "f a l e",
    "wrong": "s a l a", "sky": "l a ŋ i", "eye": "m a t a",
    "louse": "k u t u", "two": "r u a", "hear": "r o ŋ o",
}
reflexes = {
    "eat": "ʔ a i", "person": "k a n a k a", "house": "h a l e",
    "wrong": "h a l a", "sky": "l a n i", "eye": "m a k a",
    "louse": "ʔ u k u", "two": "l u a", "hear": "l o n o",
}

chron = infer_chronology(hawaiian, protos, reflexes)
undet = sum(p.status == "undetermined" for p in chron.precedences)
print(f"best={chron.best_score}/{chron.total}, optimal={chron.optimal_orders}/{chron.orders_evaluated}")
for p in chron.established():
    counts = dict(Counter(k for _, ks in p.interactions for k in ks))
    print(f"{p.earlier} < {p.later} (margin={p.margin}, {counts})")
print(f"undetermined pairs: {undet}")
# => best=9/9, optimal=60/120
# => k-glottal < t-velar (margin=3, {'counterfeeding': 2})
# => undetermined pairs: 9
```

Look closely at two details in that output:
1. Out of 120 orderings, **60 achieve 9/9** — only `k-glottal < t-velar` is
   established (`margin=3`: `eye`, `louse`, `person` break under `t-velar <
   k-glottal`, yielding counterfactual `*maʔa`, `*ʔuʔu`, `*ʔanaʔa`).
2. Why does `counts` report `{'counterfeeding': 2}` when `margin=3`? Because
   AlteruPhono's interaction classifier compares **whole-word outputs** (`A(x)`
   vs. `x`, `A(B(x))` vs. `B(x)`): on `louse` (`*kutu`), `k-glottal` already
   changes initial `k` to `ʔ` (`A(x) = ʔutu ≠ x`), masking the simultaneous
   counterfeeding on medial `t`! Linguistically `*kutu > ʔuku` witnesses
   counterfeeding (hence `margin=3`), even though the whole-word classifier
   leaves `louse` unclassified (`()`).

External comparative and philological evidence independently confirms Hawaiian's
chronology: within Eastern Polynesian / Marquesic (Wilson 1985; Marck 2000),
Northern Marquesan retains `*k` while Southern Marquesan and Tahitian shifted
`*k > ʔ` without `*t > k`; Cook's 1778 Hawaiian wordlists and modern Niʻihau
Hawaiian still preserve `[t]` variation alongside `[k]`. *(By contrast, Samoan's
`*k > ʔ` — with formal *tautala lelei* retaining `t` and colloquial *tautala
leaga* also shifting `t > k` — is an independent parallel development outside
Eastern Polynesian, not a shared subgrouping innovation with Hawaiian.)*

> **Quantitative & Formal Note — Exhaustive Search, Partial Orders, and Engine Caveats**  
> Formally, `infer_chronology` evaluates permutations of a cascade's $n$ laws
> and extracts the **strict partial order** (the set of pairwise precedences
> that hold in every best ordering found):
>
> - Let $S^*$ be the best regular-set count achieved across evaluated
>   orderings, and $S^*(j < i)$ the best achieved with $L_j$ before $L_i$.
>   Precedence $L_i < L_j$ is `established` iff $\text{margin} = S^* -
>   S^*(j < i) = |\text{support}| - |\text{against}| > 0$ (where `against`
>   lists sets regular *only* under the reversed order).
> - **Exhaustive vs. local search:** Up to `max_exhaustive=8` laws, every
>   permutation ($n! \le 40{,}320$) is scored (`chron.exhaustive == True`).
>   Above 8 laws ($9! = 362{,}880$), `infer_chronology` switches to seeded
>   hill-climbing local search (`chron.exhaustive == False`, pairwise-swap
>   restarts). When `exhaustive` is `False`, **none** of `best_score`,
>   `established`, or `undetermined` is guaranteed globally valid —
>   `established` means only *"held in every best ordering encountered by the
>   search"*, and pairs whose reverse direction was never visited are omitted.
>   *(Note also that Python `alteruphono/chronology.py` uses Python's RNG with
>   a visited-order cache, whereas C99 `ap_chronology_infer` uses SplitMix64
>   without deduplicating revisits across restarts, so identical seeds do not
>   follow identical search trajectories across Python and C.)*
> - **Untagged & deterministic evaluation:** `infer_chronology` ignores
>   morphological tags (`only`/`unless`) and law probabilities
>   (`optional`/`sporadic`/`prob`) — a law carrying `only=...` becomes a no-op
>   during chronology inference, and optional laws run deterministically at
>   `prob=1.0`.
> - **Helper methods & arrow convention:** `chron.contradicted()` lists
>   established precedences that contradict the cascade's given order, and
>   `chron.summary()` prints a full readable report — note that `summary()`
>   displays `best_order` with `>` (`"A > B"` meaning $A$ then $B$), whereas
>   this handbook writes `<` for "precedes".

---

> **What the Engine Cannot Decide**  
>
> 1. **External chronology for undetermined pairs:** When laws act on disjoint
>    phonological domains (Guaraní sibilants vs. final nasals; Hawaiian
>    `k > ʔ` vs. `r > l`), internal phonology cannot date them. Relative timing
>    must come from **comparative subgrouping** (which clade shares which
>    innovation), **loanword stratigraphy** (e.g., Spanish loans into Guaraní
>    or Latin loans into Germanic; see `historia`), **morphological leveling
>    and doublets**, or **dated philological texts** (Carochi's 1645 Nahuatl
>    macrons, Montoya's 1639 Old Guaraní, Cook's 1778 Hawaiian wordlists).
> 2. **Sensitivity to law formulation:** Chronological proofs hold strictly
>    relative to the laws you wrote. Telescoping `*ts > *s > h` into `ts > h`
>    erases the feeding/counterfeeding proof with `*tʃ > s`; conversely,
>    including a notational cleanup step like `+ > :null:` alongside real sound
>    laws can manufacture spurious "established" precedences.
> 3. **Pull chain vs. push chain:** Identical surface outputs (`*kai > ʔai`,
>    `*mata > maka`) can be generated by a sequential counterfeeding pull chain
>    (`k > ʔ` then `t > k`) or a simultaneous push chain (`t > k ; k > ʔ`).
>    Distinguishing them requires comparative daughter evidence or variationist
>    records of intermediate phonetic stages.

---

## Further Reading

- Alkire, T., & Rosen, C. (2010). *Romance Languages: A Historical
  Introduction*. Cambridge University Press.
- Biggs, B. (1978). The history of Polynesian phonology. In S. A. Wurm &
  L. Carrington (Eds.), *Second International Conference on Austronesian
  Linguistics: Proceedings* (Pacific Linguistics, C-61, pp. 691–716).
  Canberra: Australian National University.
- Campbell, L. (2013). *Historical Linguistics: An Introduction* (3rd ed.).
  Edinburgh University Press / MIT Press.
- Campbell, L., & Langacker, R. W. (1978). Proto-Aztecan vowels: Parts I–III.
  *International Journal of American Linguistics*, 44(2): 85–102; 44(3):
  197–210; 44(4): 262–279.
- Carvalho, F. O. de (2022). On the Guaranian evidence for two
  Proto-Tupi-Guarani affricates. *Diachronica*, 39(4), 489–521.
- Dakin, K. (1982). *La evolución fonológica del protonáhuatl*. UNAM.
- Gordon, M. J. (2013). Investigating chain shifts and mergers. In J. K.
  Chambers & N. Schilling (Eds.), *The Handbook of Language Variation and
  Change* (2nd ed., pp. 203–219). Wiley-Blackwell.
- Greenhill, S. J., & Clark, R. (2011). POLLEX-Online: The Polynesian Lexicon
  Project Online. *Oceanic Linguistics*, 50(2), 551–559.
- Hock, H. H. (1991). *Principles of Historical Linguistics* (2nd ed.). Mouton
  de Gruyter.
- Hoenigswald, H. M. (1960). *Language Change and Linguistic Reconstruction*.
  University of Chicago Press.
- Jensen, C. (1998). Comparative Tupí-Guaraní morphosyntax. In D. C.
  Derbyshire & G. K. Pullum (Eds.), *Handbook of Amazonian Languages*, Vol. 4
  (pp. 489–618). Mouton de Gruyter.
- Karttunen, F. (1983). *An Analytical Dictionary of Nahuatl*. University of
  Texas Press.
- Kaufman, T. (1981). *Comparative Uto-Aztecan Phonology*. Unpublished MS.
- Kiparsky, P. (1968). Linguistic universals and linguistic change. In E. Bach
  & R. T. Harms (Eds.), *Universals in Linguistic Theory* (pp. 170–202).
  Holt, Rinehart and Winston.
- Kiparsky, P. (1971). Historical linguistics. In W. O. Dingwall (Ed.),
  *A Survey of Linguistic Science* (pp. 576–649). University of Maryland.
- Kiparsky, P. (1973). Abstractness, opacity and global rules. In O. Fujimura
  (Ed.), *Three Dimensions of Linguistic Theory* (pp. 57–86). TEC.
- Labov, W. (1994). *Principles of Linguistic Change, Vol. 1: Internal Factors*.
  Blackwell.
- Launey, M. (2011). *An Introduction to Classical Nahuatl* (trans. C. Mackay).
  Cambridge University Press.
- Lemle, M. (1971). Internal classification of the Tupi-Guarani linguistic
  family. In D. Bendor-Samuel (Ed.), *Tupi Studies I* (pp. 107–129). SIL.
- Manaster Ramer, A. (1996). On Whorf's Law and related questions of Aztecan
  phonology and etymology. *International Journal of American Linguistics*,
  62(2), 176–187.
- Marck, J. (2000). *Topics in Polynesian Language and Culture History*
  (Pacific Linguistics, 504). Canberra: Australian National University.
- Martinet, A. (1952). Function, structure, and sound change. *Word*, 8(1),
  1–32.
- Martinet, A. (1955). *Économie des changements phonétiques*. Bern: Francke.
- Osthoff, H., & Brugmann, K. (1878). *Morphologische Untersuchungen auf dem
  Gebiete der indogermanischen Sprachen*, Vol. 1. Hirzel.
- Penny, R. (2002). *A History of the Spanish Language* (2nd ed.). Cambridge
  University Press.
- Pope, M. K. (1934). *From Latin to Modern French with Especial Consideration
  of Anglo-Norman*. Manchester University Press.
- Richter, E. (1934). *Beiträge zur Geschichte der Romanismen I: Chronologische
  Phonetik des Französischen bis zum Ende des 8. Jahrhunderts*. Niemeyer.
- Ringe, D., & Eska, J. F. (2013). *Historical Linguistics: Toward a
  Twenty-First Century Reintegration*. Cambridge University Press.
- Rodrigues, A. D. (1984/1985). Relações internas na família lingüística
  Tupí-Guaraní. *Revista de Antropologia*, 27/28, 33–53.
- Saussure, F. de (1916). *Cours de linguistique générale*. Payot.
- Schleicher, C. O. (1998). *Comparative and Internal Reconstruction of the
  Tupi-Guarani Language Family*. PhD dissertation, University of
  Wisconsin–Madison.
- Whorf, B. L. (1937). The origin of Aztec *tl*. *American Anthropologist*,
  39(2), 265–274.
- Wilson, W. H. (1985). Evidence for an Outlier source for the Proto Eastern
  Polynesian pronominal system. *Oceanic Linguistics*, 24(1/2), 85–133.
