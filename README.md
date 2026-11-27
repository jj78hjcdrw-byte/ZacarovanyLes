# Začarovaný les

Textová RPG hra do terminálu, napísaná v jazyku C ako projekt na predmet Jazyk C.

Hráč zablúdil v začarovanom lese. Aby sa dostal von, musí poraziť pavúka, vlka, škriatka, medveďa a nakoniec Lesného ducha. Za víťazstvá dostáva XP a levely, vďaka ktorým zvládne silnejšie príšery. Cestou stretne čarodeja, s ktorým sa môže porozprávať.

## Kompilácia a spustenie

Hra funguje iba na Windows, lebo používa knižnicu `<conio.h>`. Kompilácia cez MSYS2:

```
gcc hra.c -o hra.exe
.\hra.exe
```

## Ovládanie

Netreba stláčať Enter, hra reaguje hneď po stlačení klávesy. Enter sa používa iba pri zadaní mena.

| Kláves | Akcia |
|---|---|
| `w` `a` `s` `d` | pohyb hore / doľava / dole / doprava |
| `q` | koniec hry |
| `1`–`4` | výber v boji, dialógu a menu |

## Mapa

Mapa má 11 × 23 políčok. Hráč môže chodiť po celom lese a dostať sa ku každej príšere, len východ `X` stráži Lesný duch. Každá príšera má odporúčaný level – keď je hráč slabší, hra ho upozorní a opýta sa, či chce naozaj bojovať. Z lesa sa dá odísť až po porazení všetkých príšer.

```
TTTTTTTTTTTTTTTTTTTTTTT
T@....TTTTTT....TTTTTTT
TTTT...P........TT..W.T
TTT.....TT......T.....T
TT.......TTTT........TT
T.....T...TTTT..S...TTT
T..V..TT...TTT.....TTTT
TT....TTT...TTT.....TTT
TTTTTTTT.....M.......TT
TX..L.......TTTTTTT...T
TTTTTTTTTTTTTTTTTTTTTTT
```

| Znak | Význam |
|---|---|
| `@` | hráč |
| `T` | strom |
| `.` | cesta |
| `W` | čarodej |
| `X` | východ z lesa |
| `P` | Pavúk (HP 25, Útok 9, Obrana 2) – level 1 |
| `V` | Vlk (HP 40, Útok 13, Obrana 4) – level 2 |
| `S` | Škriatok (HP 55, Útok 17, Obrana 6) – level 3 |
| `M` | Medveď (HP 72, Útok 20, Obrana 8) – level 4 |
| `L` | Lesný duch (HP 105, Útok 23, Obrana 9) – level 5, boss |

## Implementované prvky

| Prvok | Funkcie | Popis |
|---|---|---|
| **Quality of Life** | `precitajZnak`, `vymazObrazovku`, `pockajNaKlaves` | Ovládanie bez Enter cez `_getch()` z `<conio.h>`. Pred každým ťahom sa obrazovka vymaže (`system("cls")`), takže mapa sa prekresľuje na rovnakom mieste |
| **Mapa** | `vypisMapu`, `pohniHraca`, `pocetPriser` | 2D mapa 11×23 (`char mapa[11][24]`), hráč sa môže voľne pohybovať, pohyb WASD, stromy blokujú cestu, východ `X` sa otvorí až po porazení všetkých príšer |
| **Boj** | `boj`, `chceBojovat`, `rozhodniSilnyUder`, `vypocitajPoskodenie`, `najdiPriseru` | Boj s 5 príšerami. Hráč aj príšery majú HP, útok a obranu. Príšera občas pripraví silný úder (2× poškodenie) a hráča vopred varuje – vtedy sa oplatí brániť. Akcie: útok, obrana (tretina poškodenia), liečivý lektvar (5 na celú hru, +40 HP), útek (pred bossom nie). |
| **Levely** | `pridajXp`, `zvysLevel` | Za porazenie príšery hráč dostane XP. Levely 1–5 (XP: 20, 50, 90, 140). Pri leveli +15 Max HP, +3 útok, +2 obrana a plné HP |
| **Dialóg** | `dialogSCarodejom` | Rozhovor s čarodejom s výberom odpovedí a 5 rôznymi koncami: požehnanie sily (+1 útok), požehnanie zdravia (+10 Max HP), lekcia pokory (+15 XP), prekliatie (−2 obrana), nič sa nestane |

## Boj

Každé kolo si hráč vyberie jednu akciu, potom útočí príšera:

| Akcia | Účinok |
|---|---|
| `1` Útok | poškodenie = útok − obrana príšery + náhoda(0–3), minimálne 1 |
| `2` Obrana | hráč dostane len tretinu poškodenia |
| `3` Lektvar | +40 HP, hráč má 5 lektvarov na celú hru |
| `4` Útek | návrat na cestu (pred Lesným duchom sa utiecť nedá) |

Pred každým ťahom si príšera náhodne vyberie, či udrie silno (50 %, boss 55 %). Silný úder spôsobí dvojnásobné poškodenie, ale príšera ho vopred ohlási:

```
!!! Medved sa napina... chysta SILNY UDER! !!!
```

Hráč, ktorý len útočí, často prehrá. Treba sa brániť pred silnými údermi a šetriť lektvary na bossa.

## Povolania

Hráč si na začiatku vyberie povolanie (`enum Profesia`):

| Povolanie | HP | Útok | Obrana |
|---|---|---|---|
| Bojovník (`FIGHTER`) | 60 | 9 | 4 |
| Mág (`MAGE`) | 50 | 12 | 3 |
| Zlodej (`THIEF`) | 50 | 8 | 6 |

Texty v hre sú bez diakritiky, aby sa správne zobrazovali v každom termináli (aj vo Windows konzole).
