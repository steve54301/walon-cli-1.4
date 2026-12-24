# walon 1.4 — English / French / Walloon command-line dictionary

A single-file C++17 tool that translates words and short phrases between
English, French and Walloon, in either the standard **rifondou walon**
spelling or the regional **Feller** spellings (Liège, Namur, Charleroi,
Bastogne/south). The dictionary is compiled in, so the program is one file
with no dependencies.

Built off data from Lucien Mahin's Les 3000 mots walons, which is the basis 
for Motî d' potche edited by Yannick Bauthière.  And information provided 
by Lorint Hendschel.


## Usage

```
walon [options] WORD...        look up each word (quote phrases)
walon [options] < words.txt    one word or phrase per line
walon [options] -i             interactive prompt
```

| Switch | Meaning |
|---|---|
| `-f`, `--from LANG` | input: `en`, `fr`, `wa` (rifondou), `feller` (default `en`) |
| `-t`, `--to LANG` | output: `en`, `fr`, `wa`, `feller` (default `wa`) |
| `-d`, `--dialect NAME` | Feller region: `liege`, `namur`, `charleroi`, `south`, `any` (default `any`) |
| `-v`, `--verbose` | show the other languages, context, word type and book page |
| `-a`, `--all` | every match, not just the best |
| `-n`, `--limit N` | max results per word (default 12) |
| `-u`, `--unchecked` | include rows flagged for review |
| `-g`, `--gloss` | translate a sentence (grammar-aware between English and Walloon; word by word for French) |
| `-c`, `--conj` | print the conjugation table of a Walloon verb |
| `--analyze` | analyse a conjugated Walloon form (infinitive, tense, person) |
| `--grammar FILE` | use another grammar TSV instead of the built-in one |
| `--no-fuzzy`, `--dist N` | control the closest-spelling fallback for Walloon input |
| `--tsv`, `--json` | machine-readable output |
| `--data FILE` | use another lexicon TSV instead of the built-in one |
| `--dialects` | print the rifondou → Feller rules |
| `-x`, `--examples [N]` | add N example sentences (default 3) from the parallel text, in Walloon, English and French |
| `--corpus` | search the parallel text only (input in `-f en`, `fr` or `wa`) |
| `--corpus-file FILE` | use another sentence TSV (`french`, `walloon`, `english`) instead of the built-in one |
| `--stats`, `--version`, `-h` | info |

## Examples

```
$ walon house
house  →  måjhon, manaedje, lodjî

$ walon -f feller -d liege mohon pèhon
mohon  →  moxhon, måjhon
pèhon  →  pexhon

$ walon -f feller -t en pèchon nwêr
pèchon  →  fish
nwêr  →  black, dark, obscure

$ walon -f wa -t feller -d namur tchapea
tchapea  →  tchapia

$ walon -t feller -d liege fish
fish  →  pèhon, pîhî, pèhî

$ walon -f fr -t wa -v maison
maison
  måjhon    [English: house; French: maison; f; p. 270]
  manaedje    [English: house; French: maison; m; p. 94]

$ walon -f wa -t en majhon          # misspelt: closest spelling is used
majhon  →  house, home, residence
```

## Sentences and grammar

With `-g`, English ↔ Walloon goes through a small grammar engine (`grammar.hpp`, data in
`grammar.tsv`):

```
$ walon -g "she did not eat the apple"
Ele n' a nén magnî li peme.
$ walon -g "my house is big"
Mi måjhon est grande.
$ walon -g "do you want to drink a beer?"
Est ç' ki vos voloz boere ene bire ?
$ walon -f wa -t en -g "dji t' voe voltî"
I love you.
$ walon -f wa -t en -g "i n' a nén peu vini"
He could not come.
$ walon -g "he gives it to me"
I mel dene.
$ walon -g "I want you to sing"
Dji vou ki vos tchantoxhe.
$ walon -g "I have no bread"
Dji n' a nén d' pwin.
$ walon -c tchanter            # conjugation table (with subjunctive and passé simple)
$ walon --analyze tchantrans   # tchanter (to sing), future, nos
```

What it handles: subject and object pronouns (object pronouns go before the verb); all the
indicative tenses — present, imperfect (*I was singing / used to sing*), future, conditional,
perfect (*dj' a tchanté* = I sang / I have sung; Walloon uses *awè* for every verb), pluperfect,
future perfect and conditional perfect; imperatives (*Tchantez !*, *Tchantans !*, *Ni tchantez nén !*);
*going to*,
*can*/*want* + infinitive, negation *n' … nén*, articles with gender, contractions (*å, al, ås, do,
del, des*), possessives, *ci … ci/la* demonstratives, adjectives before the noun with feminine
and plural agreement, prepositions, yes/no questions (*Est ç' ki …*), wh-questions, and verb idioms
(*awè fwin* = be hungry, *vey voltî* = love).

Since 1.3 the forms follow the reference ("formes de référence") of Lorint Hendschel's grammar
of Walloon, Li Croejhete Walone, which is written in rifondou:

- object pronouns as the reference writes them: *djel voe* (I see him), *dji m' voe*, *dji l' a
  veyou*, *i nel voet nén*; indirect objects *lî* / *lzî* before the verb: *dji lî dene li pwin*,
  *i lzî cåze*, *i mel dene* (he gives it to me); after a command: *dinez mel !*, *dinez mi li pwin !*
- stressed pronouns after a preposition: *avou lu*, *po leye*, *avou zels*; *c' est da mi* (it's mine)
- negation: *n' … rén* (nothing), *n' … måy* (never), *n' … pus* (no longer), *nolu n' …* (nobody),
  *nén d' pwin* (no bread / not any bread)
- questions with a question word + *ç' ki*: *wice ç' k' i vikèt ?*, *cwand ç' ki vos vnoz ?*
- the present subjunctive after *ki*: *dji vou ki vos tchantoxhe* (I want you to sing),
  *i fåt ki dji tchante* (I must sing)
- *c' est* for *it is / this is*; *i fwait froed* for *it is cold*
- phrases without a verb stay phrases: *the children of the village* → *les efants do viyaedje*

### Learned from the parallel text (1.4)

Version 1.4 ran every short English sentence of *The Day Monsieur Came Back* (979 sentences
of 2–12 words) through `walon -g` and compared the result with the translator's Walloon
(`tools/compare_parallel.py`; chrF score, 0–100). The differences that kept coming back were
turned into rules and data:

- **how the translator asks questions**: with *vos* the verb comes first and the pronoun is
  dropped (*Comprindoz ?*, *L' avoz veyou ?*, *Estoz la ?*; negative *N' alez v' nén … ?*); with
  *i* / *ele* the pronoun follows the verb (*A-t i …?*, *E-st i possibe ?*, *Aveut i …?*)
- **verbs**: for about 70 English verbs and phrasal verbs, the Walloon verb the translator used
  most (`ENVERB` rows in `grammar.tsv`): *go in* → *moussî*, *go out* → *moussî foû*,
  *come back* → *rivni*, *get up* → *si lever* (reflexive: *i s' a levé*), *look at* → *loukî*,
  *wait* → *ratinde*, *hear* → *etinde*, *think* → *sondjî*, *give up* → *rinoncî*, *need* →
  *aveur mezåjhe di* …
- **words the dictionary lacks** (`ENWORD`): *valet* → *vårlet*, *tray* → *platea*, *terrace* →
  *terasse*, *traction engine* → *locomobile* … with the gender taken from the articles the
  translator uses; these also answer plain lookups (`walon valet`)
- **names** (`NAME`): *Alex* → *Zande*, *Monsieur* → *Monsieu*, *Meuse* → *Mouze*, *Sambre* →
  *Sambe* …; other capitalised words are kept as names, without an article
- *there is / there was* → *i gn a / i gn aveut* (*i gn a pont d' pwin*); *one of the* → *onk
  des / ene des*; *not yet* → *nén co*; *very / completely* → *foirt / tot*; *Alex's hat* →
  *li tchapea da Zande*; *what a pity!* → *kéne pitié !*; ages (*mi fi a shijh ans*)
- sentences starting with *and, but, now, then, yes, well, maybe …* (*Et …*, *Asteure, …*)
- dialogue tags: *"It's clean," he said.* → *C' est nete, a-t i dit.*
- *to* + verb: *a* after a noun (*des raecenes a ricurer*, *rén a dire*), *po* otherwise;
  *without knowing* → *sins sawè*
- commands without "!" (*Look at that.* → *Loukîz çoula !*, *Come here!* → *Vnoz vaici !*)

Scores before → after: average chrF 42.9 → 47.2; sentences with no unknown word 377 → 499;
sentences identical to the translator's 12 → 21; sentences scoring 70 or more 65 → 110.
The translator often rewrites freely (*Good Lord!* → *Maria todi !*), so no rule-based system
will come close on every sentence; the score is for measuring progress. To repeat it:

```
python3 tools/compare_parallel.py ./walon compare.tsv
```

What it doesn't: more than one clause per sentence (a second clause after *when*, *because* is
only partly handled), relative clauses, and free word order. Unknown words are shown in [brackets].

Verb tables: the -er and -i classes follow published rifondou tables (Wiktionary *tchanter*;
Li Rantoele lessons for *fini*). The irregular verbs and the -î and -e classes were converted
from L. Léonard's Namur grammar (*One saye di creûjète di nosse patwès*, 1952) to rifondou
spelling and should be checked by a Walloon speaker. Version 1.3 aligned the endings with the
reference forms of croejhete.walon.org: imperfect *dji tchantéve … nos tchantins, i tchantint*,
-î verbs *dji magnîve*, conditional *nos tchantrins, i tchantrint*, the *mete* model (*dji met,
ti mets, i met*), the *netyî* model (*dji neteye, nos netians*), subjunctive (*ki nos tchantanxhe,
ki vos tchantoxhe, k' i tchantèxhe*; irregular *seuye, åye, våye, fwaixhe, pôye, voeye, vénxhe*)
and passé simple (*dji tchanta, nos tchantîs*; East Walloon and literary use). The older forms
(*nos tchanténs*) are still recognised when translating from Walloon. Futures like *magnrè*
are built on the 1st person present, as the grammar describes.
Edit `grammar.tsv` and run `make grammar_data.inc walon` to correct or add forms.

## How Feller works here

The book is in rifondou only. Feller forms are **generated by rule** from each
rifondou word (`walon --dialects` prints the table): for example `xh` → Liège
`h`, Namur `ch`; `ea` → Liège `ê`, Namur `ia`; `å` → Liège `å`, Namur `ô/â`;
`ae` → Liège `è`, Namur `a`; `oe` → Liège `eû`, Namur `wè`.

Feller input is matched in three steps: an exact generated form, then a
"spelling skeleton" that collapses these regional differences, then the closest
spelling by edit distance. Real Feller spellings vary by village and writer, and
Walloon vocabulary itself differs by region (a Liège word may not be in this
dictionary at all), so treat Feller output as a guide, not an authority.

## Changes

- **1.4** Rules and vocabulary learned by comparing walon's output with the translator's
  Walloon in the parallel text (see "Learned from the parallel text"): question inversion,
  about 70 verb choices and phrasal verbs, reflexive verbs, about 30 nouns, names, *i gn a*,
  *onk des*, *nén co*, dialogue tags, opening words, *to* + verb, commands without "!".
  Prefixed irregular verbs (*aprinde*, *divni*) conjugate like *prinde*, *vini*; *drovi* added.
 
## Limits

- It is a dictionary with a rule-based grammar layer, not a full translator: see
  "Sentences and grammar" for what sentence translation covers.
- English lookup understands simple inflections (*eats*, *houses*, *cities*).
- English glosses were translated from the book's French.
- It will likely never do as well as the various AI models (Gemni, ChatGPT).  However those
- require a login or API hook to use externally.  This is mostly for my learning and
- frustration and to promote an open source alternative.

## Building

Linux / macOS:
```
g++ -std=c++17 -O2 -o walon walon.cpp        # or: make
```
Windows, Visual Studio developer prompt:
```
cl /std:c++17 /O2 /EHsc /utf-8 /bigobj walon.cpp
```
Windows from Linux (MinGW): `make walon.exe`. CMake: `cmake -B build && cmake --build build`.

On Windows the program switches the console to UTF-8 and reads its arguments as
Unicode, so accented words work in cmd and PowerShell. Use a font with
Walloon letters (Cascadia, Consolas) to see å, ê, î correctly.

To update the dictionary, grammar or example sentences: edit `lexicon.tsv`,
`grammar.tsv` or `corpus.tsv`, then `make walon` (the Makefile regenerates
`walon_data.inc` / `grammar_data.inc` / `corpus_data.inc` with `gen_data.py`).
`./tests.sh` runs the regression tests.

