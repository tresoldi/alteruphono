# F2: blind Proto-Romance by correspondence sets

The first blind reconstruction by the comparative method in this programme:
Proto-Romance from six Romance daughters, with Latin hidden until the
reconstruction was on disk. Data: IE-CoR (Heggarty et al. 2023, CC BY 4.0),
its Spanish, Portuguese, Catalan, French, Italian and Romanian forms with
their expert cognate sets; forms quoted below are IE-CoR's.

## The order of the work

1. The method and the bench script were written and run on the daughters
   alone. The reconstruction step drops every Latin row as it reads IE-CoR.
2. The expected divergences of a correct reconstruction from Classical Latin
   were written down from Penny (2002), each with a page and a verbatim
   quote, in `reconstruction-F2-expectations.md`, together with the scorer
   that applies them. Both were committed (9817768) and pushed before the
   scorer had been run.
3. The scorer was then run once. It records the hash of the reconstruction
   it scores (sha256 9404511b...) before it reads Latin.
4. One correction to the daughters' side was made after that run and is
   reported apart (below): it does not replace the first numbers.

The method was not tuned on Latin. It was revised four times while its
output on the daughters was inspected, before any score existed: the
alignment (progressive along the stated tree, profile against profile,
in place of the library's consensus alignment), changes among rhotics made
neutral, the ratio of unnatural to natural costs lowered from 2.7 to 1.7,
and the voting rules of the set groups (below). The author of these
revisions knows Latin; the inspection was blind only in the sense that no
Latin form and no score was read.

## The method

The comparatist's steps, as library code
(`alteruphono.comparative.correspondence`, a pure-Python first
implementation; the column-wise `reconstruct_proto` is kept as the
baseline):

1. **Alignment.** Each group of forms is aligned progressively along a
   stated tree: Western Romance (Spanish, Portuguese, Catalan, French)
   first, then Italian, then Romanian, the standard first splits. A rising
   diphthong the daughter's own stress produces (Spanish *ie*, *ue*; Italian
   *iɛ*, *uɔ*; French *wa*, *jɛ*; Romanian *e̯a*, *o̯a*, *je*) is one reflex,
   aligned on its nucleus. Stress comes from each daughter's spelling by its
   accent rules; Romanian is unmarked.
2. **Correspondences.** Every column gives a correspondence: the tuple of
   the six languages' segments (a gap where a form has nothing, nothing
   where a language has no form in the set), with its environments (what
   precedes and follows, front vowel or not, stress, the edge of the word)
   and the sets that attest it.
3. **Set groups.** Correspondences are merged by four stated relations: a
   missing language (compatible, but without a vote, since a correspondence
   that lacks Italian cannot tell an Italian *p* from an Italian *b*); a gap
   in one language that does not change what the correspondence points to
   (a loss); a known conditioned split of one language; and complementary
   distribution of two recurrent set groups whose heads agree in at least
   half the languages and which share a plausible source. Groups sharing an
   environment contrast and stay apart.
4. **Assignment.** Each set group gets one proto-segment, the attested value
   (or nothing) that minimises the summed cost of its attestations under
   weighted parsimony on the tree. The costs are directional: voicing,
   spirantisation, loss, palatalisation, degemination, centralisation,
   nasalisation and diphthongisation cost less than their reverses; a vowel
   gained next to a consonant cluster costs less than one gained elsewhere;
   a consonant gained costs most. The tree gives each of the three branches
   one vote.
5. **Proto-forms.** Each set's proto-form is the sequence of its columns'
   proto-segments.

Three reconstructions are compared: the library's column-wise majority on
IE-CoR's forms (the baseline); the same criteria as the new method (its
tokenisation, alignment, tree and costs) applied column by column within
each set, without pooling; and the correspondence-set method.

## What the correspondence sets look like

199 of IE-CoR's 330 Romance cognate sets have at least two of the six
daughters. They give 936 distinct correspondences, of which 126 recur; these
fall into 394 set groups, 116 of them attested more than once. The merges:
352 by a missing language, 140 by a gap, 48 by complementary distribution,
2 by a known split; 322 correspondences fit more than one head and were
attached to the best (recorded as ambiguous). Five examples:

* Spanish θ : Portuguese s : Catalan s : French s : Italian tʃ :
  Romanian tʃ, word-initially before a front vowel, in three sets (*cinco*
  'five', *ceniza* 'ash', *cielo* 'sky'). It does not merge with k : k : k :
  k : k : k, because that set also occurs before front vowels (in the
  continuants of *qu*-), so the two contrast and point to two
  proto-segments: the k and the palatal tʃ. The six daughters all
  palatalise, so this is what they warrant; the expectations accept it
  (E9).
* Spanish s : Portuguese ʃ : Catalan s : French nothing : Italian nothing :
  Romanian j, word-finally, in *tres/três/tres/trois/tre/trei* and
  *dos/dois/dos/deux/due/doi*. It is merged by complementary distribution
  with the s : ʃ : s : nothing : s : s of the interior, and the group points
  to s: the Romanian *-i* of *trei*, *doi* is read as a reflex of final s.
* Spanish e : Portuguese e : Catalan ɛ : French wa : Italian e : Romanian
  e, stressed (*tres/trois*): the close-mid tonic vowel, reconstructed e.
* Italian e alone, ten times, nearly all word-final (mostly the infinitive
  *-re*: *morire*, *venire*, *dormire*): the method keeps the vowel, as a
  loss in Western Romance and in Romanian is cheaper than a gain in
  Italian.
* *noche/noite/nit/nuit/notte/noapte* 'night': the Latin cluster is spread
  over two columns, nothing : j : nothing : nothing : nothing : p, and
  tʃ : t : t : nothing : tː : t. No daughter has a k there, so the method,
  which proposes only attested values, gives p t. This is the limit of
  reconstructing from attested values alone.

## Scores

116 of the 199 sets have a Latin form in the same IE-CoR cognate set (71
with all six daughters, 22 with five). NED is the normalised segment edit
distance (mean over sets); exact is the number of sets reproduced
exactly; "PR" is the comparison with the Proto-Romance lattice that the
expectations build from the same Latin (each Latin position with the
segments the thirteen items allow).

| | NED vs Latin | exact vs Latin | NED vs PR | exact vs PR |
|---|---|---|---|---|
| column-wise majority (baseline) | 0.594 | 1 | 0.369 | 11 |
| same criteria, column by column | 0.529 | 3 | 0.257 | 31 |
| correspondence sets | 0.534 | 3 | 0.262 | 30 |

Share of the Latin positions of each class not reproduced (vs Latin / vs
PR); insertions are charged to the next position's class:

| class (positions) | baseline | columns | sets |
|---|---|---|---|
| stressed vowel (116) | 0.991 / 0.586 | 0.853 / 0.319 | 0.845 / 0.328 |
| other vowels (45) | 0.756 / 0.667 | 0.556 / 0.444 | 0.556 / 0.444 |
| consonants (292) | 0.418 / 0.356 | 0.346 / 0.253 | 0.356 / 0.260 |
| final syllable (177) | 0.955 / 0.463 | 0.831 / 0.350 | 0.836 / 0.356 |

Against Classical Latin the stressed vowel is almost never "right", and it
should not be: quantity is gone and ĭ, ē and ŭ, ō have merged. Against
Proto-Romance the stressed vowel is the method's best class.

Restricted to the 93 sets with five or six daughters the two new
reconstructions tie (NED vs PR 0.257, 26 exact each); with all six, 0.261
and 17 exact each.

**The pooling of the correspondence-set method adds nothing measurable here
over the same criteria applied column by column.** Of the 116 scored sets,
the two differ in 14: the sets method is closer to Proto-Romance in 2
(*quattuor*, *arbor*), farther in 5 (*prope*, *nāsus*, *cor*, *capillī*,
*mulier*), equal in 7. The large gain over the baseline (NED 0.369 to
0.257, exact 11 to 31) comes from the criteria themselves: the tree-guided
alignment, the treatment of diphthongs as reflexes, the branch votes and
the directional costs. With about 200 sets, most correspondences occur
once (810 of 936), so there is little to pool; the method's distinctive
steps, the merging of complementary sets and the inheritance of a group's
reading by its sparse members, act on few columns, and where they act they
are as often wrong as right.

## The expected divergences

Departures from IE-CoR's Latin that the expectations predict, counted on
the correspondence-set reconstruction (successes against Proto-Romance):

| item | count |
|---|---|
| E1 loss of vowel length | 44 |
| E2 seven tonic vowels | 29 |
| E3 five atonic vowels | 4 |
| E4 final vowels | 26 |
| E5 the diphthongs ae, oe, au | 6 |
| E6 loss of h | 2 |
| E7 loss of final m | 43 |
| E8 the continued form (accusative, oblique stem, Penny's etyma such as *ossum*) | 86 |
| E9 palatalised velars (permitted) | 6 |
| E10 consonantal v, intervocalic b | 17 |
| E11 hiatus | 3 |
| E12 early syncope next to r, l | 8 |
| E13 ns reduced to s | 0 |
| total | 274 |

The baseline has 251 and the column-wise reconstruction 271. E8 counts
the segments by which the continued form differs from the citation, once
per set where the continued form is the closer reference.

Missed expectations, where the reconstruction keeps the Latin value and
Proto-Romance should differ: 18, mostly a short tonic o or e kept as close
o, e where the open ɔ, ɛ is expected (11). The open vowels are recovered
where Italian, Portuguese and Catalan agree on them, and lost where a
Spanish diphthong is set against a close vowel in Romanian and French.

## Real errors

179 departures that no item allows: 68 insertions (consonant positions 30,
final syllable 19, stressed vowel 11, other vowels 8), 15 losses, and 96
substitutions. Of the substitutions, 63 have an acceptable value in some
daughter of the set (a wrong choice), and 33 have none (no daughter
continues the Proto-Romance segment, so a method that proposes attested
values cannot reach it). By position and kind, the largest are consonant
insertions (30), final insertions (19), other consonant changes (12),
stressed-vowel insertions (11), final losses (11), and vowel for
consonant or consonant for vowel in the final syllable (10 each).

The 86 sets with any error, read one by one, fall by their main cause
into these types (the reading is the author's, not computed):

* **Another formation in one or more daughters, about 38 sets.** IE-CoR's
  cognate sets are root-level, so derivatives sit beside the simplex: *comer*
  beside *edere*, *cantare* beside *canere*, *nuotare/a înota* beside
  *nāre*, *corazón* beside *cor*, *montaña* beside *mōns*, *giorno* beside
  *diēs*, *estar sentado* beside *sedēre*. The method reconstructs what the
  daughters share, which is often not the Latin lexeme. This is a data
  question, not a sound question (comparatist-review item 9).
* **The Romanian infinitive particle, 7 sets.** IE-CoR writes Romanian
  infinitives with *a* (*a muri*, *a dormi*), and the method reconstructs a
  Romanian-only vowel as old, since two losses cost more than one gain
  where no cluster explains it.
* **Clusters no daughter keeps, about 8 sets**: *kt* (*nox*, *pectus*), *kl*
  (*auris*, *oculus*, *uetus*), *sk* before a front vowel (*piscis*), and
  geminates Italian alone keeps or lacks the word for (*siccus*, *annus*).
* **The tonic vowel, 8 sets**: ŏ, ĕ kept as close vowels (*nouus*,
  *dens*, *uentus*), the Italian learned *lingua*, the raised vowel of
  *lungo/lung*, Spanish *serpiente*.
* **The final syllable, 7 sets**: a final vowel lost where Italian is absent
  or outvoted (*ardēre*, *bibere*, *quīnque*, *nōmen*).
* **Alignment, 7 sets** (*formīca*, *umbilīcus*, *molere*, *uidēre*).
* **A glide after a velar, 2 sets** (*cornū*, *collum*): Spanish *cue-* is
  kept as k w, not as a diphthong, and the Spanish-only w is kept.
* **Length, 4 sets**: the geminate of *ossum* lost (the form is otherwise
  *ɔso*, the ossu type the expectations name), Italian *acqua*, *freddo*.
* **The pooling itself, 2 sets**: *capillī* takes b from a Western group
  that lacks Italian, and *nāsus* a palatal from a complementary merge.

The known-split relation found three pairs, and two of them (Italian e
against w, Romanian a against r) are alignment artefacts on two
attestations each: with this little data, complementary distribution is
easy to find by accident.

## A correction after the first run

The Romanian particle is a fault of the daughters' tokenisation (IE-CoR
marks it off with a morpheme boundary; the boundary was dropped and the
particle kept). With the particle and a following reflexive *se* dropped
(`romance_blind.py --drop-particle`), and nothing else changed:

| | NED vs PR | exact vs PR | real errors |
|---|---|---|---|
| baseline | 0.352 | 13 | 248 |
| columns | 0.245 | 34 | 166 |
| sets | 0.255 | 33 | 172 |

The ranking is unchanged. These numbers were made after the scores were
seen and are not a test.

## What this shows

* The comparative method's criteria, stated in advance, recover a
  recognisably Proto-Romance form for about a quarter of the sets exactly
  (30 of 116) and lower the distance to Proto-Romance from 0.369 to 0.26;
  against Classical Latin the same reconstructions score far worse (0.53),
  because they are right where Latin and Proto-Romance part: no quantity,
  no final m, no h, the accusative and *ossum*, seven tonic vowels.
* The gain comes from the criteria, not from pooling evidence across sets.
  At this size the sets are mostly singletons, and the sets method's
  distinctive steps are neutral to slightly harmful.
* Most of what remains wrong is not the method's: other formations in the
  cognate sets, the Romanian particle, and segments no daughter continues.

## What to do next

* Etymon-level sets: split IE-CoR's root-level sets into formations, or
  score only the sets where every daughter continues the same formation, so
  that the method is scored on sound correspondences alone.
* Unattested proto-segments: allow a candidate that no daughter has when it
  is the natural source of the attested values (the k of *nox* from
  j t, tʃ, tː, pt), which is how a comparatist reaches it.
* A larger lexicon (IE-CoR's 170 meanings give few recurrent sets); the
  pooling can only help where correspondences recur.
* The system: the 394 set groups should be read as a phoneme inventory with
  its distribution (comparatist-review item 10), and the minimal contrasts
  (36 pairs of recurrent groups differing in one language in a shared
  environment) checked by hand.
* A C core once the method is settled; and the tonic vowel's open/close
  contrast, which needs a better account of the Spanish diphthongs against
  the Romanian and French reflexes.

## Reproducing

    PYTHONPATH=. python3 scripts/bench/reconstruction/romance_blind.py reconstruct
    PYTHONPATH=.:scripts/bench/induction python3 scripts/bench/reconstruction/score.py \
        --collatinus lemmes.la

Outputs go to `bench/reconstruction/out/` (git-ignored): the
reconstructions, the set groups (`sets.jsonl`), the scored sets and the
scores. Collatinus (GPL) is read locally for the oblique stems and is not
committed.
