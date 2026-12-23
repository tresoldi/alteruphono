# F2: expected divergences of blind Proto-Romance from Classical Latin

Written and committed before the scoring step was run (see the git history:
this file and the scorer precede any score). The reconstruction is made from
six Romance daughters in IE-CoR (Spanish, Portuguese, Catalan, French,
Italian, Romanian) with Latin hidden. A correct comparative reconstruction
should recover the latest common ancestor of these six, spoken
Proto-Romance, not the Classical Latin that IE-CoR cites. Where the two
differ, a departure from IE-CoR's Latin is a success, not an error. This
file lists those departures in advance, each from Penny (2002), *A History
of the Spanish Language*, 2nd ed., CUP, with the printed page and a
verbatim quote from the PDF's text layer (ligatures and combining marks as
the text layer gives them; IE-CoR's Latin is CC BY 4.0, Heggarty et al.
2023).

Penny writes a history of Spanish, so each item below is restricted to what
he states for spoken Latin, or for Romance generally, not for Spanish
alone. What he gives as Western or Spanish innovations (intervocalic
voicing, degemination, loss of final vowels, prothesis before s plus
consonant, diphthongisation of the open mid vowels) are daughter changes:
a correct reconstruction keeps the Latin value there, and a departure is an
error.

## How the scorer uses the list

For every scored set the scorer builds, from IE-CoR's Latin form, a lattice
of acceptable Proto-Romance segments: at each Latin position the segments
the items below allow (and the loss of the segment, where an item allows
loss). A reconstructed segment that differs from the Latin but lies in the
lattice is an *expected divergence* (a success against Proto-Romance),
counted by item. One that differs and lies outside it is a *real error*. A
reconstructed segment identical to the Latin where the lattice expects
something else (a short tonic e kept as e, say) is counted apart, as a
*missed expectation*. Stress is computed on the Latin by the penultimate
law (the scorer reads Latin only after the reconstruction is on disk) and
decides which item applies to each vowel.

Two further steps are notation, not expectations: IE-CoR writes the Latin
labiovelar as one segment and the daughters' sometimes as one, sometimes as
two, so both are read as k followed by w; and IE-CoR writes the Latin
single r without the tap/trill distinction, so it matches either.

## The items

**E1. Loss of distinctive vowel length** (all positions). Penny p. 45: "the
loss of the distinctive feature of length, the functional load carried by
this feature being transferred to that of aperture". Applied: no vowel of
the reconstruction carries length; a long vowel matches its short
counterpart where E2 to E4 do not say otherwise.

**E2. The seven-vowel tonic system.** Penny p. 47: "a merger between tongue-
heights 3 and 4, and a consequent reduction from nine phonemes to seven in
tonic position", and "the phonemes written ĭ and ē have merged in /e/,
and, on the other hand, the phonemes written ŭ and ō have merged in /o/".
The short mid vowels are open: p. 45, "ĕ = /e/: [ε] ŏ = /o/: [ɔ]". Applied
to the stressed vowel: ī as i; ĭ and ē as e; ĕ as ɛ; ā and ă as a; ŏ as ɔ; ō
and ŭ as o; ū as u.

**E3. The five-vowel system in non-final atonic syllables.** Penny p. 56:
"in atonic syllables, ĕ and ŏ merged early with their long counterparts",
and "The ten vowels of early Latin (which appear unchanged in literary
Latin) were reduced in spoken Latin to the ﬁve shown above". Applied: ī as
i; ĭ, ē, ĕ as e; a as a; ŏ, ō, ŭ as o; ū as u.

**E4. Final vowels.** Penny p. 57: "brought severe decrease of energy to
ﬁnal syllables, with consequent intense merger and some loss", and "It is
evident that the contrast between ﬁnal /i/ and /e/ was maintained in spoken
Latin." For the back vowels, p. 58: "A contrast between ﬁnal /u/ and /o/ is
also evident in pre-literary Spanish". Applied to the vowel of an
unstressed final syllable: ī as i; ĭ, ē, ĕ as e; a as a; ŏ, ō as o; ŭ and
ū as o or u (the source of the contrast is not certain from Penny, so both
are accepted). Loss of a final vowel is not expected: it is Western.

**E5. The Latin diphthongs.** Penny p. 53: "The three Latin diphthongs, ae,
oe and au, were reduced to simple vowels, although at different rates."
For ae and oe the reduction is spoken Latin; ae gives the open vowel
(Penny's caelum written /kέlo/ on the same page; "in a few cases ae was
reduced to /e/" is also accepted). For au the reduction "was at ﬁrst limited
to non-patrician varieties and to certain words", and it happened "as
happened in most Romance languages, but not all; cf. Gal.-Port. /ou/, Occ.
/au/". Applied: tonic ae as ɛ or e, atonic ae as e, oe as e, with the glide
lost; au kept as a and w, or as o with the w lost.

**E6. Loss of h.** Penny p. 61: "/h/ (which was strictly glottal rather than
velar) was lost by the ﬁrst century bc". Applied: Latin h is expected to be
absent.

**E7. Loss of final m.** Penny pp. 84 to 85, where p. 84 ends with "Final
-m" and p. 85 goes on: "was eliminated in the ﬁrst century bc, except in a
few frequent monosyllables, where it survives as /n/". Applied: word-final m
after a vowel is expected to be absent; in a monosyllable n is also
accepted.

**E8. The form continued: accusative, oblique stem, spoken-Latin
formations.** Penny p. 119: "the surviving Spanish noun-forms more closely
resemble the Classical Latin accusative than any other case"; p. 118, the
analogical extension that "led to the loss of /-s/ in those (usually
nominative) singular instances where it hitherto occurred"; p. 122, the
ossu type: "os/ossa similarly was ousted by spoken Latin ossum/ossa, whence
hueso(s)". IE-CoR cites nouns in the nominative. Applied: the lattice is
built twice, on the citation form and on the form the daughters continue
(the -us and -is nominatives with -um and -em; Penny's etyma where he cites
one, such as ossum; the third-declension oblique stem, from the Collatinus
lemma file, which is GPL and read locally only), and the scorer takes the
closer. Each segment by which the continued form differs from the citation
is counted once as an E8 divergence when that form is taken. The -ir class
shift and the -ēre infinitives are Spanish and are not applied.

**E9. Palatalisation of velars before front vowels (permitted).** Penny p.
65: k and g "when followed by a front vowel, were palatal- ized in later
spoken Latin", and "In spoken Latin, this assimilatory fronting process was
continued and exaggerated, so that the allophone of /k/ used before front
vowels came to be palatal ([tʃ])". All six daughters palatalise, so their
common ancestor may have had the palatal: before a front vowel, k matches k,
tʃ, ts, c or kʲ, and g matches ɡ, dʒ, dz, ɟ, ʒ or j. The Latin value is also
accepted.

**E10. Consonantal v, and b between vowels.** Penny p. 72: "Just as
non-syllabic i was consonantized in spoken Latin, so too was non-syllabic
v", and p. 65: "The merger of -b- and -v- in spoken Latin (2.5.3.1) must
also be borne in mind." Applied: consonantal w (not after k) matches w, β, v
or b; b between vowels matches b, β or v.

**E11. Hiatus.** Penny p. 60: "hiatus was more frequently destroyed by
converting the weaker vowel into a glide", and the alternative, "loss of the
weaker vowel (see 2.3.2 for the concept of ‘weaker’), a result which is
almost regular where the two vowels were identical". Applied: an unstressed
vowel directly before another vowel matches its own E3 value, the glide (j
for a front vowel, w for a back one), or loss.

**E12. Early loss of intertonic vowels next to r or l.** Penny p. 59: "In
certain environments (contact with /ɾ/ or /l/, sometimes with /n/ or /s/),
intertonics were frequently lost in spoken Latin. This conditioned loss,
which is evident in all Romance languages". Applied: an unstressed vowel
that is neither in the first nor in the final syllable, next to r or l,
may be lost.

**E13. ns reduced to s.** Penny p. 75: "Note that the group ns was reduced
to the simple consonant /s/". Applied: n before s may be lost.

## Not expected (a departure is an error)

Intervocalic voicing and degemination (Western), prothesis before s plus
consonant (Western and spoken Latin of the west; Italian and Romanian
lack it), loss of final s (Italian and Romanian), loss of final vowels,
diphthongisation of the open mid vowels, the -ir class shift, the
palatalisation of l and n groups, and the later changes of each daughter.

## What the list cannot settle

Penny's evidence is Spanish-centred, and the six daughters are not all of
Romance (no Sardinian, which keeps k before front vowels and distinguishes
the vowels differently). E9 and the au half of E5 are therefore permitted
alternatives, not predictions, and items E11 and E12 accept loss where it
is optional. The lattice is generous where Penny is uncertain and strict
where he is not; a real error is a departure that none of the thirteen
items allows.
