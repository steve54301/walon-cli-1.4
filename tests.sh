#!/bin/sh
# Regression tests: each line is  expected-substring | walon arguments
W=${WALON:-./walon}
pass=0; fail=0
check() { exp="$1"; shift; out=$("$W" "$@" 2>&1); case "$out" in *"$exp"*) pass=$((pass+1));; *) fail=$((fail+1)); echo "FAIL: walon $* -> $out (expected: $exp)";; esac; }
check "måjhon"        house
check "tchanter"      "to sing"
check "magnî"         eats
check "måjhon"        -f fr -t wa maison
check "house"         -f wa -t en måjhon
check "house"         -f wa -t en majhon
check "maison"        -f wa -t fr måjhon
check "måjhon"        -f feller -d liege mohon
check "pexhon"        -f feller -d liege pèhon
check "pexhon"        -f feller -d namur pèchon
check "tchapea"       -f feller -d namur tchapia
check "fish"          -f feller -t en pèchon
check "black"         -f feller -t en nwêr
check "tchapia"       -f wa -t feller -d namur tchapea
check "pèhon"         -t feller -d liege fish
check "horse"         -f feller -d namur -t en tchivau
check "dog"           -f wa -t en -g "li tchén"
check '"rifondou":"måjhon"' --json house
check "rows:"         --stats
# grammar: English -> Walloon
check "Li tchén magne do pwin."            -g "the dog eats bread"
check "Dji vos inme."                      -g "I love you"
check "Mi måjhon est grande."              -g "my house is big"
check "Nos alans a Lidje dimwin."          -g "we are going to Liège tomorrow"
check "Dj' a fwin."                        -g "I am hungry"
check "Ele n' a nén magnî li peme."        -g "she did not eat the apple"
check "Dj' a veyou li tchén."              -g "I have seen the dog"
check "Dji va tchanter."                   -g "I am going to sing"
check "Wice est l' eglijhe ?"              -g "where is the church?"
check "Cwè ç' ki vos voloz ?"                 -g "what do you want?"
check "Dji n' pou nén vini ouy."           -g "I can not come today"
# grammar: Walloon -> English
check "The dog eats some bread."           -f wa -t en -g "li tchén magne do pwin"
check "I love you."                        -f wa -t en -g "dji t' voe voltî"
check "She did not eat the apple."         -f wa -t en -g "ele n' a nén magnî li peme"
check "I am hungry."                       -f wa -t en -g "dj' a fwin"
check "The children play in the garden."   -f wa -t en -g "les efants djouwèt dins li djårdén"
check "He could not come."                 -f wa -t en -g "i n' a nén peu vini"
check "What do you want?"                  -f wa -t en -g "Cwè ç' ki vos voloz ?"
check "Do you want to drink a beer?"       -f wa -t en -g "Est ç' ki vos voloz boere ene bire ?"
# conjugation and analysis
check "tchantrè"                           -c tchanter
check "finixhans"                          -c fini
check "tchanter (to sing), future, nos"    --analyze tchantrans
check "vey (to see), present, dji"         --analyze voe
# tenses
check "Dji tchantéve."                     -g "I used to sing"
check "Dj' årè tchanté."                   -g "I will have sung"
check "Dj' åreu tchanté."                  -g "I would have sung"
check "Dj' aveu tchanté."                  -g "I had sung"
check "Tchantez !"                         -g "sing!"
check "Tchantans !"                        -g "let's sing!"
check "Ni tchantez nén !"                  -g "don't sing!"
check "I was singing."                     -f wa -t en -g "dji tchantéve"
check "I had sung."                        -f wa -t en -g "dj' aveu tchanté"
check "I will have sung."                  -f wa -t en -g "dj' årè tchanté"
check "I would have sung."                 -f wa -t en -g "dj' åreu tchanté"
check "I had not eaten."                   -f wa -t en -g "dji n' aveu nén magnî"
check "Let's sing!"                        -f wa -t en -g "tchantans !"
check "Don't sing!"                        -f wa -t en -g "ni tchantez nén !"
check "Mi vatche a morou."                 -g "my cow died"
check "My cow died."                       -f wa -t en -g "mi vatche a morou"
check "il a morou"                         died
check "Mi vatche moûrt."                   -g "my cow is dying"
# parallel text (1.1)
check "Zande a moussî."                    -f fr -t wa -g "Alex entra."
check "Le ciel est tout blanc."            -f wa -t fr -g "Li cir est tot blanc."
check "examples:"                          -x castle
check "Li tchestea est fayé"               -x castle
check "130 sentences"                      -f wa --corpus tchestea
check "parallel sentences (French/Walloon/English): 2704" --stats
check "\"examples\":["                     --json -x 1 cow
check "walon 1.4"                          --version
# learned from the parallel text (1.4)
check "Zande a moussî."                    -g --corpus-file /dev/null "Alex went in."
check "Comprindoz ?"                       -g --corpus-file /dev/null "Do you understand?"
check "L' avoz veyou ?"                    -g --corpus-file /dev/null "Did you see it?"
check "E-st i possibe ?"                   -g --corpus-file /dev/null "Is it possible?"
check "I n' a nén co rinoncî."             -g --corpus-file /dev/null "He has not given up yet."
check "I s' a levé."                       -g --corpus-file /dev/null "He got up."
check "Onk des tchivås aveut morou."       -g --corpus-file /dev/null "One of the horses had died."
check "I gn aveut on feu."                 -g --corpus-file /dev/null "There was a fire."
check "Li tchapea da Zande est rodje."     -g --corpus-file /dev/null "Alex's hat is red."
check "C' est nete, a-t i dit."            -g --corpus-file /dev/null "It's clean, he said."
check "Ké bouneur !"                       -g --corpus-file /dev/null "What happiness!"
check "Mi fi a shijh ans."                 -g --corpus-file /dev/null "My son is six"
check "Vnoz vaici !"                       -g --corpus-file /dev/null "Come here!"
check "Loukîz çoula !"                     -g --corpus-file /dev/null "Look at that."
check "vårlet"                             valet
check "Li cir est tot blanc."              -g --corpus-file /dev/null "The sky is completely white."
# reference forms from croejhete.walon.org (1.3)
check "Djel voe."                          -g --corpus-file /dev/null "I see him"
check "Dji nel voe nén."                   -g --corpus-file /dev/null "I don't see him"
check "Dji l' a veyou."                    -g --corpus-file /dev/null "I have seen him"
check "I mel dene."                        -g --corpus-file /dev/null "he gives it to me"
check "Dji lî dene li pwin."               -g --corpus-file /dev/null "I give him the bread"
check "I lzî cåze."                        -g --corpus-file /dev/null "he talks to them"
check "Elle est avou zels."                -g --corpus-file /dev/null "she is with them"
check "C' est da mi."                      -g --corpus-file /dev/null "it is mine"
check "I met."                             -g --corpus-file /dev/null "he puts"
check "Nos tchantins."                     -g --corpus-file /dev/null "we were singing"
check "I magnrint."                        -g --corpus-file /dev/null "they would eat"
check "Dji n' a nén d' pwin."              -g --corpus-file /dev/null "I have no bread"
check "Dji n' tchante måy."                -g --corpus-file /dev/null "I never sing"
check "Nolu n' tchante."                   -g --corpus-file /dev/null "nobody sings"
check "I fåt ki dji tchante."              -g --corpus-file /dev/null "I must sing"
check "Dji vou ki vos tchantoxhe."         -g --corpus-file /dev/null "I want you to sing"
check "Wice ç' k' i vikèt ?"               -g --corpus-file /dev/null "where do they live?"
check "les efants do viyaedje"             -g --corpus-file /dev/null "the children of the village"
check "Dinez mel !"                        -g --corpus-file /dev/null "give it to me!"
check "tchantanxhe"                        -c tchanter
check "seuye"                              -c esse
check "He gives it to me."                 -f wa -t en -g --corpus-file /dev/null "I mel dene."
check "I never sing."                      -f wa -t en -g --corpus-file /dev/null "Dji n' tchante måy."
check "I must sing."                       -f wa -t en -g --corpus-file /dev/null "I fåt ki dji tchante."
check "I want you to sing."                -f wa -t en -g --corpus-file /dev/null "Dji vou ki vos tchantoxhe."
# English side of the parallel text (1.2)
check "Zande a moussî."                    -f en -t wa -g --corpus-file /dev/null "Alex went in."
check "Alex went in."                      -f wa -t en -g "Zande a moussî."
check "Le château est malade"              -f en -t fr -g "The castle is sick; it is in a cold sweat."
check "en: The castle is sick"             -x castle
check "19 sentences"                       -f en --corpus pond
check "Dj' aveu tchanté."                  -g --corpus-file /dev/null "I had sung"
echo "passed $pass, failed $fail"
[ $fail -eq 0 ]
