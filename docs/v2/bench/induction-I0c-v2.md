# I0c, cascade v2: Penny's Latin to Spanish laws repaired

Penny's (2002) laws, as I0c first encoded them (47 laws,
`latin_spanish.py`), were tested at two ends: IE-CoR's 108 Latin–Spanish
cognate pairs, and the 298 Old Spanish forms Penny cites with their etyma
(histling `foundations/f1a/osp-checkpoints-v1.md`). The two tests and the
exceptions ledger (histling `foundations/f1a/exceptions-ledger-v1.md`)
found laws missing, laws in the wrong place, and laws worded too narrowly
or too broadly. Version 2 of the cascade repairs them, from Penny only:
every law added, moved or restated cites his page, and its quote is in
histling `foundations/f1a/penny-laws.md` (section *Cascade v2*) and in the
ledger's YAML, checked against the PDF text layer.

* code: `scripts/bench/induction/cascade_v2.py` (`LAWS_V2`, 84 laws, 2
  ancillary; `CHANGES`, the 28 changes from v1, each with the steps that
  undo it);
* run: `latin_spanish.py --cascade v2`. Version 1 stays the default and is
  unchanged, so `induction-I0c.md`, `induction-I0c-morph.md` and the Latin
  section of `induction-I4out.md` still reproduce;
* the same development caveat as before: the laws were repaired with these
  pairs and these checkpoints in view. Penny's statements bound what was
  written, not a held-out set.

## The changes from v1

Each change is measured by undoing it alone in v2 (its laws dropped, its
v1 rule or place restored): what v2 then loses is what the change gains,
and what v2 then wins back is what it costs. Endpoints: IE-CoR pairs,
named by the Spanish word. Checkpoints: Old Spanish forms, by histling's
checkpoint id. A change can gain nothing alone where another supplies the
same form, and can keep a form v1 already had where another change of v2
depends on it (the move of the voicing before diphthongisation keeps
*cuello* and *cuerno* once the loss of -d- comes after the syncope).

| change | kind | Penny | endpoints gained | lost | checkpoints gained | lost |
|---|---|---|---|---|---|---|
| accent-hiatus: the accent moves to the more open vowel of a hiatus (mujer) | new | p. 42, §2.3.1 (muliere, /muljέre/) | 0 | 0 | 2: acuela, orcuelo | 0 |
| accent-antepenult: the antepenult rule no longer gives a second accent where a penult rule has placed one | restated | p. 41, §2.3.1 (3) | 0 | 0 | 1: morziello | 2: cuchiello, cuchiello2 |
| assimilation: the spoken-Latin assimilations pt, ps, rs, mn and the reduction of ns | new | p. 75, Table 2.5; p. 75 ('the group ns was reduced to the simple consonant /s/') | 0 | 0 | 11: cacar, dano, essos, mes, mesa, meses, osso, rocar, roto, setmana, yesso | 0 |
| hiatus-early: glide formation in hiatus moved before the vowel mergers (and so before the loss of g), long vowels included | moved | p. 60, §2.4.3.4 | 0 | 0 | 4: ostria, reina, roido, roido2 | 1: playa |
| g-front-loss: intervocalic g before a front vowel lost in spoken Latin, and identical vowels in hiatus reduced (frío) | new | p. 68 (digitu, dedo; frīgidu, frío); p. 60, §2.4.3.4 (identical vowels in hiatus) | 1: *frío* | 0 | 0 | 0 |
| ae-atonic: atonic ae gives /e/ | new | p. 56, §2.4.3.1 (ae as /e/: praecōne, pregón) | 0 | 0 | 1: edad | 0 |
| yod-ts: t, k + yod give [ts] (geminate [tts] from tt, kk, kt, sk + yod; d + yod after a consonant) | new | p. 63, §2.5.2.2(1) (geminate [tts]); p. 65, §2.5.2.2(4) (d + [j] after a consonant); p. 63, §2.5.2.2(1) | 2: *cabeza*, *corteza* | 0 | 16: acada, acuela, berca, braco, cacar, calca, collaco, coraca, erizo, macana, marco, orcuelo, pieca, placa, pozo, rocar | 0 |
| yod-dj: d, g + yod give the geminate [ʝʝ], lost after a front vowel | new | p. 64, §2.5.2.2(4); p. 64, §2.5.2.2(4) (sedeam, sea) | 0 | 0 | 4: faya, poyo, rayar, rayo | 0 |
| tl: -t(v)l- joins -cl- (vetulu) | new | p. 70, §2.5.2.4 (-t(v)l-: vetulu, viejo) | 0 | 0 | 0 | 0 |
| ks: /ks/ gives [ɪs], then /ʃ/ before a vowel | new | p. 69, §2.5.2.4 (-x-: [ɪs]); p. 69 (-x- as /ʃ/); p. 70 (not before a third consonant: freisno) | 0 | 0 | 6: coxo, dixe, freisno, madexa, madexa2, texo | 0 |
| gn: -gn- gives /ɲ/ | new | p. 70, §2.5.2.4 (-gn- as /ɲ/) | 0 | 0 | 3: estano, lena, puno | 0 |
| ult: (u)lt joins ct (multu, mucho) | new | p. 70, §2.5.2.4 ((u)lt-); p. 50 ([moɫto], [moɪto]) | 0 | 0 | 1: mucho | 0 |
| metaphony: metaphony by Penny's table of five environments (the raising of o to u, of e to i and of a to e added; one process, no feeding) | restated | p. 48, §2.4.2.1; pp. 49-50 (the table of five environments) | 1: *lluvia* | 0 | 9: fecho, freisno, madexa, madexa2, mucho, poyo, puno, ruvio, texo | 0 |
| ict: the glide of -ct- absorbed after i (frito) | new | p. 70, §2.5.2.4 (frīctu, frito) | 0 | 0 | 1: fito | 0 |
| cons-cl: consonant + pl, cl, fl gives /tʃ/ (ancho) | new | p. 72, §2.5.2.6 ((cons.)pl-, cl-, fl-) | 0 | 0 | 1: ancho | 0 |
| geminate-tts: sk and kk before a front vowel give the geminate [tts], which escapes voicing | restated | p. 73, Table 2.4 (/sk/(e/i)); pp. 66-67, §2.5.2.3 (geminate /tts/: pascēre, pascer); pp. 66-67, §2.5.2.3 (/kk/ and /sk/ gave a geminate /tts/: flaccidu) | 0 | 0 | 1: pascer | 0 |
| g-initial: initial g before a front vowel gives /ʝ/, lost before atonic /e/ | new | p. 67, §2.5.2.3 (gypsu, yesso); p. 67, §2.5.2.3 (∗yermano, ermano; ∗yenero, enero) | 0 | 0 | 3: enojo, ermano, yesso | 0 |
| lenition-before-diphthong: lenition before diphthongisation (dozientos) | moved | p. 54, §2.4.2.6 (ĕ, ŏ) | 2: *cuello*, *cuerno* | 0 | 4: cuemo, dozientos, morziello, trezientos | 0 |
| lenition-table-2.6: v1's loss of -d-, -g- split into Penny's fricatisation (before voicing) and loss (after the late syncope) | replaced | p. 76, Table 2.6 (3); p. 78, Table 2.10; p. 81, Table 2.14; p. 76, Table 2.6 (4); p. 87 (judgar: grouped before the loss); ancillary (OSp. /d/ = [ð], /ɡ/ = [ɣ]: one phoneme each, p. 78, p. 81) | 1: *verde* | 0 | 2: sedze, tredze | 0 |
| lenition-f: intervocalic f lenited (provecho) | new | p. 77, Table 2.8 (prōfectu, provecho); p. 83, Table 2.17 (/fɾ/) | 0 | 0 | 4: abrego, bebra, provecho, ravano | 1: defesa |
| lenition-s: intervocalic s voiced to /z/, devoiced again in the sixteenth century | new | p. 76 (casa = /káza/); p. 79, Table 2.11; p. 98, §2.6.2 (2) | 0 | 0 | 4: casa, llosa, mesa, meses | 0 |
| kw: the glide of qu lost except before /a/ (tonic /a/ word-initially) | new | p. 81, §2.5.3.2.8 (internal: kept before /a/); pp. 95-96, §2.5.7 (initial: kept before tonic /a/) | 0 | 0 | 2: cuemo, quinze | 0 |
| early-syncope-after: the syncope after a stressed vowel and l, r moved after lenition (salze) | moved | p. 59, §2.4.3.3 (viridis non virdis); p. 87, §2.5.5 (after lenition); p. 90 (salice, salze) | 0 | 0 | 1: salze | 0 |
| secondary-groups: the secondary groups after the late syncope: nasal place, m'n, ng'n, m'r, three-consonant groups, d'ć | new | p. 88, §2.5.5 (m't: sēmita, senda); p. 72 (amplu, ancho); p. 89, §2.5.5 (m'n as /mɾ/); p. 89, §2.5.5 (ng'n as /nɡɾ/: sanguine, sangre); p. 90, §2.5.5 (m'r as /mbɾ/; m'n as /mɾ/, then /mbɾ/); p. 89, §2.5.5 ('devoicing of the third consonant (if the second is voiceless)'); p. 89, §2.5.5 ('followed by loss of the middle consonant'); p. 89, §2.5.5 (d'ć as /ddz/, then /dz/: duodecim, doze) | 1: *nombre* | 0 | 4: ancho, andes, onze, quinze | 0 |
| final-geminates: apocope also after /ʎ/ and /z/; syllable-final /ʎ/, /ɲ/, /r/, /z/ neutralised | new | p. 58, §2.4.3.2; p. 83, Table 2.16 (mīlle, mil; pelle, piel); p. 86, Table 2.20 (mēnse, mes); p. 82, §2.5.3.2.9 (/ʎ/, /ɲ/, /r/); p. 79, §2.5.3.2.5 (/z/) | 0 | 0 | 5: cargar, galgo, mes, mill, piel | 0 |
| final-stop: the loss of final -t after the apocope (dize) | moved | p. 85, Table 2.19; p. 84 (-t still pronounced in the early 13th c.) | 0 | 0 | 0 | 0 |
| nr: r after n becomes the trill (onrrar) | new | p. 88, §2.5.5 (honōrāre, onrrar) | 0 | 0 | 1: onrrar | 0 |
| hiatus-late: the hiatus /ee/ left by the loss of -d- reduced (pie, ver) | new | p. 86, Table 2.20 (pede, pie); p. 233 (seer∼ser, veer∼ver) | 2: *ver*, *pie* | 0 | 0 | 0 |

Every change gains at one end at least, except two: the replacement of
-t(v)l- by -cl- (*viejo* then fails on the metaphony instead, Penny's own
exception) and the later loss of final -t (below). Three changes cost
checkpoints. Two of the costs are matches that the cascade reaches only by
an error once the change is undone: with v1's antepenult rule, *cultellu*
gets a second accent on its first syllable, which metaphony then raises,
giving the u of *cuchiello* (cited twice by Penny); with v1's order of the
glide formation, the g of *plagia* is lost before the i, where Penny has
g with a yod give the palatal, and an intermediate stage happens to read
*playa*. The third is a real cost: the lenition of -f- reaches *defesa*,
whose f Penny keeps unlenited because speakers felt it to begin a morpheme
(p. 77), a condition the cascade cannot see. No change costs an endpoint
pair.


## Both ends, v1 and v2

| | v1 | v2 |
|---|---|---|
| laws | 47 | 84 |
| IE-CoR pairs derived (of 108) | 57 | 64 |
| testable laws (removal breaks 2 pairs or more) | 26 | 32 |
| Old Spanish checkpoints matched (of 298) | 130 | 199 |
| matched only if /z/ is compared as /s/ | 2 | 1 |
| checkpoints matching no stage | 166 | 98 |
| matches that share one Old Spanish stage | 119 of 130 | 183 of 199 |
| law positions the endpoints allow | 1163 | 4522 |
| of these, removed by the checkpoints | 370 (32%) | 2017 (45%) |
| laws the checkpoints pin | 19 of 47 | 59 of 84 |

Endpoint pairs gained: *cabeza*, *corteza*, *frío*, *lluvia*, *nombre*,
*pie*, *ver*. None lost. Checkpoints gained: 69; none lost. The figures
for the checkpoints are histling's `tools/osp_checkpoints.py` (v2 report
`foundations/f1a/osp-checkpoints.md`, v1 report
`osp-checkpoints-v1.md`).

The testable laws: the loss of the intervocalic voiced stops is replaced
by Penny's fricatisation and loss, both testable; the late syncope,
the internal cl, the glide in hiatus, the reduction of the hiatus left by
the loss of -d-, and the change of t, k with a yod to [ts] now break two
pairs or more.

The law positions: v2 has more laws, so more positions in all; the share
the checkpoints remove rises from a third to nearly half, and three
laws in four are now constrained by some Old Spanish form.

## The defects that remain at the checkpoints

| | v1 | v2 |
|---|---|---|
| a law missing | 113 | 33 |
| the order | 8 | 2 |
| the wording of a law | 6 | 0 |
| the etymon or formation | 17 | 25 |
| irregular in Penny's account, or no account | 22 | 38 |

The missing-law defects that remain are mostly what Penny himself does not
state as a law: the raising of initial e, o by a yod, which he says "may"
happen (p. 56); ng and rg before a front vowel, with three outcomes
(p. 69); the attraction of the yod into the tonic syllable; the glide of
-uī in the perfect; the vocalisation of l in al plus consonant. The rise in
the last two rows is reclassification, not new failure: 32 words whose v1
law is now in the cascade still fail for another reason, and they are moved
to that reason (histling `osp-checkpoints.yaml`, `v2_reclassified`), for
instance *cabeça* and *poçón*, whose voiceless /ts/ Penny lists as
irregular (p. 80), and *viejo*, Penny's own exception to the metaphony
before the palatal lateral (p. 49).

The two order defects left are one paradox inside Penny: for *flaccidu*
he lists the loss of -d- among the changes before the secondary groups
form (p. 87), while *judgar*, *tredze* and *cobdicia* (p. 90) need the d
kept until after the syncope. v2 follows the second, with Table 2.6's
fricatisation and loss as separate processes (p. 76).

## The exceptions ledger

Ledger under v2 (histling `foundations/f1a/exceptions-ledger.md`):
**64 regular, 21 explained with a source, 22 proposed without a source,
1 unexplained**, against 57, 28, 22 and 1 under v1. The seven pairs v2
derives are marked `resolved_by: v2` in the YAML and listed apart; their
v1 accounts are kept. Five accounts changed cause and were rewritten for
v2 with the v1 text kept: *viejo* (now Penny's metaphony exception),
*mujer* (the accent shift is in; the raising of the initial o and the
loss of the glide after the prepalatal are not), *coser* (the reduction of
ns is in; the u of Penny's etymon is kept by the input), *sangre* (the
change of ng'n to the group with r is in, but the glide of gu survives the
syncope: Penny states its loss for qu only, p. 81), and *cola* (renamed
law).

## The knock-out benchmark on v2

Command: `latin_spanish.py --collatinus lemmes.la --kinds
substitution,deletion,insertion,merged,multi-segment --environments
classes,bundles --place --cascade v2` (Collatinus read locally; rule texts
and the per-law tables stay in the git-ignored `bench/induction/out/`).
The comparison is with the same command under v1
(`induction-I0c-morph.md`).

| | v1 | v2 |
|---|---|---|
| testable laws knocked out | 26 | 32 |
| all 108 pairs: full@3 | 4 of 26 | 7 of 32 |
| all 108 pairs: mean back@3 | 41% | 39% |
| derived pairs only: full@3 | 11 of 26 | 12 of 32 |
| derived pairs only: mean back@3 | 59% | 54% |
| the 25 laws testable under both, all pairs: full@3 | 3 | 4 |
| the 25 laws, all pairs: mean back@3 | 38% | 38% |
| the 25 laws, derived pairs: full@3 | 10 | 8 |
| the 25 laws, derived pairs: mean back@3 | 57% | 53% |
| full recoveries whose true position is among the tying positions (all pairs) | 4 of 4 | 5 of 7 |

(The 25 are v1's 26 without the loss of the intervocalic voiced stops,
which v2 replaces.)

**On all 108 pairs** the repaired cascade is easier to recover from: seven
laws come back whole, against four. The new full recoveries are the two
halves of Table 2.6 (the fricatisation and the loss of Latin -d-, -g-, each
restoring all 5 pairs it breaks), the glide in hiatus (moved, and testable
only now), and the simplification of the geminates, which under v1 was not
recovered at all (0%) and is now recovered whole. Less residue from missing
laws means less noise beside each knocked-out law, which is what the
repair was expected to buy. v1's loss of the voiced stops, recovered whole
under v1, is replaced by the two halves. Two laws lose their partial
recovery, the antepenult accent (25% to 0%) and metaphony (33% to 0%),
both stated more narrowly in v2 and breaking more pairs (7 and 4); the
long-penult accent falls from 75% to 44% on 16 broken pairs against 12.
The mean back@3 does not move.

**On the derived pairs only** the totals barely move (12 laws recovered
whole against 11), and on the 25 shared laws v2 recovers two fewer. As in
the v1 report, most of this is the split, not the method: the 30% held-out
draw is seeded over the pair list, and the list has 64 pairs, not 57. Ten
laws form no candidate. Nine of them break two or three pairs and now have
fewer than two in training (the disyllable accent, the glide in hiatus, t
and k with a yod, the early syncope, the internal cl, the early change of
the palatal lateral, the velar palatalisation, the late syncope, the
prepalatal sibilants); the antepenult accent breaks seven and forms none
either. Three laws that formed no candidate under v1 (atonic au, jt,
ll-nn) are now recovered whole. With laws breaking two pairs each, one pair
moving between training and held-out decides the row.

**Placement** (I4): v2 has 84 laws, so 85 positions. Of its seven full
recoveries on all pairs, five tie at the true position, with ties from 1 to
85 positions wide (v1: four of four, 5 to 48). The checkpoints, which the
benchmark does not see, remove 45% of the positions the endpoints allow
(above); the knock-out ties are the endpoints' freedom, and the
checkpoints are the means of narrowing them.


## Readings taken

Where Penny's statement admits more than one formal reading, v2 takes
one, and says so here.

* Lenition (Table 2.6, p. 76): the processes are successive where Penny
  says one's output is the next one's input. The fricatisation of Latin
  -d-, -g- comes before the voicing of -t-, -k-, so that the new voiced
  stops are not lost, and the loss of the fricative comes after the late
  syncope. An ancillary step writes the surviving fricatives as the stops
  (one phoneme each in Old Spanish).
* Metaphony (pp. 48–50): the five environments of Penny's table as one
  simultaneous law, so that one raising cannot feed another (*noche*);
  the second environment is restricted to the consonants Penny lists.
* The apocope also after the palatal lateral and after /z/ (Tables 2.16
  and 2.20: *mil*, *piel*, *mes*).
* The glide of qu: lost before every vowel but /a/ inside the word (p. 81),
  before every vowel but tonic /a/ at its start (pp. 95–96).
* The lenition of -f- ignores Penny's morpheme condition (p. 77), which the
  cascade cannot see; *defesa* is its recorded exception.
* The loss of the initial palatal before atonic e (p. 67), which Penny
  calls analogical, is applied wherever his condition holds.
* The reduction of the hiatus of two e's (p. 86, Table 2.20; p. 233) is
  applied as a law. Penny makes it lexical: *seer* and *veer* reduce,
  *creer* and *leer* keep the hiatus. No pair here contradicts the law;
  *creer* or *leer* would.
* Moving the loss of final -t after the apocope gains nothing at either
  end (*dize* matched an earlier stage under v1 too, and no IE-CoR pair
  ends in a lost -t), but the cascade's output for dīcit is no longer
  *diz*, against *dice*.

## Still failing, and why

* **At the endpoints** (44 pairs): other formations and learned words,
  which no sound law should derive (the ledger's largest types); data
  problems of IE-CoR's citation forms; the sporadic changes (*estrella*,
  *redondo*, *árbol*); and the laws above that Penny leaves without a
  condition.
* **At the checkpoints** (98): as in the table above. The 33 missing-law
  defects are almost all changes Penny describes but does not state as
  regular. The 25 etymon defects are mostly Penny's etyma cited without
  vowel quantity (*inflare*, *caballicare*, *tristitia*), so that the
  accent or the vowel comes out wrong, and verbs that moved class.
* Not attempted: the morphology step is part of v1's record and was not
  changed, so its inputs stay as they were (the u of *coser*'s etymon).
