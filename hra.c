//zacarovany les
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <conio.h>  // getch() - nacita klavesu bez stlacenia Enter (iba Windows)

#define RIADKY 11
#define STLPCE 23
#define POCET_PRISER 5
#define MAX_LEVEL 5
#define ZNAK_BOSA 'L'  // lesny duch, boss
#define POCET_LEKTVAROV 5     // kolko lektvarov ma hrac na zaciatku
#define LIECENIE_LEKTVARU 40  // kolko hp prida jeden lektvar
#define SANCA_SILNY_UDER 50       // sanca v % ze prisera udrie silno
#define SANCA_SILNY_UDER_BOSS 55  // boss ma vacsiu sancu

// Datove typy

// povolanie, ktore si hrac vyberie
enum Profesia {
    FIGHTER,
    MAGE,
    THIEF
};

// po kazdom kroku zistujeme, ci hra pokracuje alebo skoncila
enum StavHry {
    HRA_POKRACUJE,
    HRA_VYHRA,
    HRA_PREHRA
};

// vsetky udaje o hracovi na jednom mieste
struct Hrac {
    char meno[50];
    enum Profesia profesia;
    int hp;
    int hpMax;
    int utok;
    int obrana;
    int level;
    int xp;
    int x;  // stlpec na mape
    int y;  // riadok na mape
    int lektvary;
};

// jedna prisera s ktorou sa da bojovat
struct Prisera {
    char znak;  // pismeno ktorym je prisera na mape
    char meno[30];
    int hp;
    int utok;
    int obrana;
    int xp;  // kolko xp dostane hrac, ked ju porazi
    int level;  // odporucany level hraca pre tuto priseru
};

// Herne data

// mapa lesa: T je strom (cez neho sa neda prejst) a . je cesta
// W = carodej, X = vychod z lesa, ostatne pismena su prisery
// kazdy riadok je string, preto +1 kvoli '\0' na konci
const char POVODNA_MAPA[RIADKY][STLPCE + 1] = {
    "TTTTTTTTTTTTTTTTTTTTTTT",
    "T.....TTTTTT....TTTTTTT",
    "TTTT...P........TT..W.T",
    "TTT.....TT......T.....T",
    "TT.......TTTT........TT",
    "T.....T...TTTT..S...TTT",
    "T..V..TT...TTT.....TTTT",
    "TT....TTT...TTT.....TTT",
    "TTTTTTTT.....M.......TT",
    "TX..L.......TTTTTTT...T",
    "TTTTTTTTTTTTTTTTTTTTTTT"
};

// tabulka priser znak, meno, hp, utok, obrana, xp, odporucany level
const struct Prisera PRISERY[POCET_PRISER] = {
    {'P', "Pavuk",       25,  9, 2,  20, 1},
    {'V', "Vlk",         40, 13, 4,  30, 2},
    {'S', "Skriatok",    55, 17, 6,  40, 3},
    {'M', "Medved",      72, 20, 8,  50, 4},
    {'L', "Lesny duch", 105, 23, 9, 100, 5}
};

// kolko xp treba spolu na dany level
const int XP_NA_LEVEL[MAX_LEVEL + 1] = {0, 0, 20, 50, 90, 140};

// pomocne funkcie na vstup z klavesnice a vypis

// nacita cely riadok od hraca a odstrani z neho znak \n
void precitajRiadok(char *pole, int velkost) {
    if (fgets(pole, velkost, stdin) == NULL) {
        printf("\nKoniec vstupu. Dovidenia!\n");
        exit(0);
    }

    char *koniecRiadku = strchr(pole, '\n');
    if (koniecRiadku != NULL) {
        *koniecRiadku = '\0';
    } else {
        // ak bol riadok dlhsi ako pole, zvysok musime zahodit
        int c = getchar();
        while (c != '\n' && c != EOF) {
            c = getchar();
        }
    }
}

// nacita jednu klavesu hned po stlaceni, netreba Enter
char precitajZnak(void) {
    return _getch();
}

// vymaze obrazovku, aby sa mapa vykreslila vzdy na rovnakom mieste
void vymazObrazovku(void) {
    system("cls");
}

// pocka, kym hrac stlaci nejaku klavesu, aby si stihol precitat text
void pockajNaKlaves(void) {
    printf("\nStlac lubovolnu klavesu...");
    _getch();
}

// hrac si vyberie moznost od 1 po pocet
int vyberMoznost(int pocet) {
    while (1) {
        printf("Tvoja volba: ");
        char c = precitajZnak();
        if (c >= '1' && c < '1' + pocet) {
            printf("%c\n", c);  // vypiseme volbu, lebo _getch ju sam nezobrazi
            return c - '0';
        }
        printf("\nNeplatna volba, skus znova.\n");
    }
}

const char *nazovProfesie(enum Profesia profesia) {
    if (profesia == FIGHTER) {
        return "Bojovnik";
    } else if (profesia == MAGE) {
        return "Mag";
    } else {
        return "Zlodej";
    }
}

void vypisStatistiky(struct Hrac *hrac) {
    printf("  %s (%s)  LVL %d\n", hrac->meno, nazovProfesie(hrac->profesia), hrac->level);
    printf("  HP: %d/%d   Utok: %d   Obrana: %d   XP: %d",
           hrac->hp, hrac->hpMax, hrac->utok, hrac->obrana, hrac->xp);
    if (hrac->level < MAX_LEVEL) {
        printf("/%d", XP_NA_LEVEL[hrac->level + 1]);
    }
    printf("   Lektvary: %d\n", hrac->lektvary);
}

// Levely

// zvysi level a vylepsi statistiky hraca
void zvysLevel(struct Hrac *hrac) {
    hrac->level++;
    hrac->hpMax += 15;
    hrac->utok += 3;
    hrac->obrana += 2;
    hrac->hp = hrac->hpMax;  // pri novom leveli sa hrac uplne vylieci

    printf("\n*** LEVEL UP! Teraz si na leveli %d. ***\n", hrac->level);
    printf("    Max HP +15, Utok +3, Obrana +2, HP obnovene.\n");
}

// prida hracovi xp a skontroluje, ci ma dost na novy level
void pridajXp(struct Hrac *hrac, int xp) {
    hrac->xp += xp;
    printf("Ziskal si %d XP.\n", xp);

    // while, lebo za vela xp moze byt aj viac levelov naraz
    while (hrac->level < MAX_LEVEL && hrac->xp >= XP_NA_LEVEL[hrac->level + 1]) {
        zvysLevel(hrac);
    }
}

// Boj

// podla znaku na mape najde priseru v tabulke PRISERY
int najdiPriseru(char znak) {
    for (int i = 0; i < POCET_PRISER; i++) {
        if (PRISERY[i].znak == znak) {
            return i;
        }
    }
    return -1;
}

// vypocet poskodenia utok - obrana + nahodne cislo od 0 do 3
// minimalne je vzdy 1, aby boj nemohol trvat do nekonecna
int vypocitajPoskodenie(int utok, int obrana) {
    int poskodenie = utok - obrana + rand() % 4;
    if (poskodenie < 1) {
        poskodenie = 1;
    }
    return poskodenie;
}

// nahodne rozhodne, ci prisera v dalsom tahu udrie silno
int rozhodniSilnyUder(struct Prisera *prisera) {
    int sanca = SANCA_SILNY_UDER;
    if (prisera->znak == ZNAK_BOSA) {
        sanca = SANCA_SILNY_UDER_BOSS;
    }
    return rand() % 100 < sanca;
}

// ak ma hrac nizsi level ako odporucany, upozorni ho a opyta sa, ci chce bojovat
// vrati 1 = hrac chce bojovat, 0 = nechce
int chceBojovat(struct Hrac *hrac, int indexPrisery) {
    const struct Prisera *prisera = &PRISERY[indexPrisery];

    if (hrac->level >= prisera->level) {
        return 1;
    }

    printf("\nPozor! %s je na teba prilis silny.\n", prisera->meno);
    printf("Odporucany level: %d, tvoj level: %d.\n", prisera->level, hrac->level);
    printf("Naozaj chces bojovat?\n[1] Ano   [2] Nie\n");

    if (vyberMoznost(2) == 1) {
        return 1;
    }
    printf("Radsej si ustupil.\n");
    return 0;
}

// tahovy boj hraca s priserou kazde kolo hrac vyberie akciu a potom utoci prisera
// vrati 1 - hrac vyhral, 0 - hrac utiekol, -1 - hrac zomrel
int boj(struct Hrac *hrac, int indexPrisery) {
    // robim kopiu prisery, aby sa nemenili hodnoty v tabulke PRISERY
    struct Prisera prisera = PRISERY[indexPrisery];

    printf("\n=============== BOJ ===============\n");
    printf("Na ceste ti stoji %s!\n", prisera.meno);

    int silnyUder = rozhodniSilnyUder(&prisera);
    int kolo = 1;

    while (hrac->hp > 0 && prisera.hp > 0) {
        printf("\n------------------- KOLO %d -------------------\n", kolo);
        printf("  %s: HP %d/%d   Utok %d   Obrana %d\n",
               hrac->meno, hrac->hp, hrac->hpMax, hrac->utok, hrac->obrana);
        printf("  %s: HP %d   Utok %d   Obrana %d\n",
               prisera.meno, prisera.hp, prisera.utok, prisera.obrana);

        if (silnyUder) {
            printf("\n  !!! %s sa napina... chysta SILNY UDER! !!!\n", prisera.meno);
        }

        printf("\n[1] Utok   [2] Obrana   [3] Lektvar (%d)   [4] Utek\n", hrac->lektvary);

        int volba = vyberMoznost(4);
        int braniSa = 0;
        printf("\n");

        if (volba == 1) {
            int poskodenie = vypocitajPoskodenie(hrac->utok, prisera.obrana);
            prisera.hp -= poskodenie;
            if (prisera.hp < 0) {
                prisera.hp = 0;
            }
            printf("Zautocil si na %s a sposobil si %d poskodenia!\n", prisera.meno, poskodenie);
        } else if (volba == 2) {
            // obrana sa prejavi az pri utoku prisery nizsie
            braniSa = 1;
            printf("Kryjes sa. Tento tah dostanes len tretinu poskodenia.\n");
        } else if (volba == 3) {
            if (hrac->lektvary <= 0) {
                printf("Nemas uz ziadne lektvary!\n");
                continue;  // tah sa nepocita, hrac vybera znova
            }
            hrac->lektvary--;
            hrac->hp += LIECENIE_LEKTVARU;
            if (hrac->hp > hrac->hpMax) {
                hrac->hp = hrac->hpMax;
            }
            printf("Vypil si lektvar. HP: %d/%d (zostava lektvarov: %d)\n",
                   hrac->hp, hrac->hpMax, hrac->lektvary);
        } else {
            // utek, ale pred bossom to nejde
            if (prisera.znak == ZNAK_BOSA) {
                printf("Pred Lesnym duchom sa neda utiect!\n");
                continue;
            }
            printf("Utiekol si spat na cestu.\n");
            return 0;
        }

        // prisera utoci, ale len ak este zije
        if (prisera.hp > 0) {
            int poskodenie = vypocitajPoskodenie(prisera.utok, hrac->obrana);
            if (silnyUder) {
                poskodenie = poskodenie * 2;  // silny uder je dvojnasobny
            }
            if (braniSa) {
                poskodenie = poskodenie / 3;  // obrana znizi poskodenie na tretinu
            }
            hrac->hp -= poskodenie;
            if (hrac->hp < 0) {
                hrac->hp = 0;
            }

            if (silnyUder && braniSa) {
                printf("%s udrel silno, ale ubranil si sa. Len %d poskodenia.\n", prisera.meno, poskodenie);
            } else if (silnyUder) {
                printf("%s ta zasiahol SILNYM UDEROM za %d poskodenia!\n", prisera.meno, poskodenie);
            } else {
                printf("%s ti sposobil %d poskodenia.\n", prisera.meno, poskodenie);
            }

            silnyUder = rozhodniSilnyUder(&prisera);
        }

        kolo++;
    }

    printf("\n===================================================\n");

    if (hrac->hp <= 0) {
        printf("\nPadol si v boji proti %s...\n", prisera.meno);
        return -1;
    }

    printf("\nPorazil si %s!\n", prisera.meno);
    pridajXp(hrac, prisera.xp);
    return 1;
}

// Dialog

// rozhovor s carodejom kde hrac vybera odpovede
void dialogSCarodejom(struct Hrac *hrac) {
    printf("\n============== DIALOG ==============\n");
    printf("Carodej: \"Zdravim, %s. Co ta privadza do tohto lesa?\"\n", hrac->meno);
    printf("[1] \"Hladam cestu von.\"\n");
    printf("[2] \"Nic ti do toho, starec.\"\n");
    printf("[3] \"Musim ist.\"\n");

    int volba = vyberMoznost(3);

    if (volba == 1) {
        printf("\nCarodej: \"Cesta von vedie len cez vsetky prisery. Vyber si dar.\"\n");
        printf("[1] \"Daj mi silu!\"\n");
        printf("[2] \"Daj mi zdravie.\"\n");

        if (vyberMoznost(2) == 1) {
            // koniec 1 carodej prida utok
            hrac->utok += 1;
            printf("\nCarodej sa dotkne tvojej zbrane. Utok +1.\n");
            printf("(Koniec dialogu 1/5: Pozehnanie sily)\n");
        } else {
            // koniec 2 carodej prida max hp
            hrac->hpMax += 10;
            hrac->hp += 10;
            printf("\nCarodej ti poda elixir. Max HP +10.\n");
            printf("(Koniec dialogu 2/5: Pozehnanie zdravia)\n");
        }
    } else if (volba == 2) {
        printf("\nCarodej: \"Aky drzy! Ospravedlnis sa?\"\n");
        printf("[1] \"Prepac, nechcel som byt hruby.\"\n");
        printf("[2] \"Ani nahodou.\"\n");

        if (vyberMoznost(2) == 1) {
            // koniec 3 hrac sa ospravedlni a dostane xp
            printf("\nCarodej: \"Pokora je tiez sila.\"\n");
            printf("(Koniec dialogu 3/5: Lekcia pokory)\n");
            pridajXp(hrac, 15);
        } else {
            // koniec 4 prekliatie, hrac strati obranu
            hrac->obrana -= 2;
            if (hrac->obrana < 0) {
                hrac->obrana = 0;
            }
            printf("\nCarodej ta prekline. Obrana -2.\n");
            printf("(Koniec dialogu 4/5: Prekliatie)\n");
        }
    } else {
        // koniec 5 hrac odide a nic sa nestane
        printf("\nCarodej: \"Ako chces.\" Rozplynie sa v hmle.\n");
        printf("(Koniec dialogu 5/5: Nic sa nestalo)\n");
    }
}

// Mapa

// vypise mapu po riadkoch, na mieste hraca vypise @
void vypisMapu(char mapa[][STLPCE + 1], struct Hrac *hrac) {
    printf("\n");
    for (int i = 0; i < RIADKY; i++) {
        printf("  ");
        for (int j = 0; j < STLPCE; j++) {
            if (i == hrac->y && j == hrac->x) {
                printf("@");
            } else {
                printf("%c", mapa[i][j]);
            }
        }
        printf("\n");
    }
    printf("\n  @ ty   T strom   W carodej   X vychod z lesa\n");
    printf("  P pavuk   V vlk   S skriatok   M medved   L lesny duch\n\n");
}

// spocita, kolko priser este zostalo na mape
int pocetPriser(char mapa[][STLPCE + 1]) {
    int pocet = 0;
    for (int i = 0; i < RIADKY; i++) {
        for (int j = 0; j < STLPCE; j++) {
            if (najdiPriseru(mapa[i][j]) != -1) {
                pocet++;
            }
        }
    }
    return pocet;
}

// pohne hraca o jedno policko a zisti, na co narazil
enum StavHry pohniHraca(char mapa[][STLPCE + 1], struct Hrac *hrac, int dx, int dy) {
    int novyX = hrac->x + dx;
    int novyY = hrac->y + dy;

    // kontrola, aby hrac nevysiel mimo mapy
    if (novyX < 0 || novyX >= STLPCE || novyY < 0 || novyY >= RIADKY) {
        return HRA_POKRACUJE;
    }

    char policko = mapa[novyY][novyX];

    // strom - hrac sa nepohne
    if (policko == 'T') {
        return HRA_POKRACUJE;
    }

    // carodej zacne sa dialog
    if (policko == 'W') {
        dialogSCarodejom(hrac);
        mapa[novyY][novyX] = '.';  // po rozhovore carodej zmizne z mapy
        pockajNaKlaves();
        return HRA_POKRACUJE;
    }

    // vychod funguje az ked su vsetky prisery porazene
    if (policko == 'X') {
        if (pocetPriser(mapa) > 0) {
            printf("Les ta nepusti, kym su tu prisery!\n");
            pockajNaKlaves();
            return HRA_POKRACUJE;
        }
        return HRA_VYHRA;
    }

    // ak je na policku prisera, zacne sa boj
    int index = najdiPriseru(policko);
    if (index != -1) {
        if (!chceBojovat(hrac, index)) {
            pockajNaKlaves();
            return HRA_POKRACUJE;  // hrac si to rozmyslel a ostava na mieste
        }
        int vysledok = boj(hrac, index);
        pockajNaKlaves();  // aby hrac videl, ako boj skoncil
        if (vysledok == -1) {
            return HRA_PREHRA;
        }
        if (vysledok == 0) {
            return HRA_POKRACUJE;  // hrac utiekol, takze ostava na svojom mieste
        }
        mapa[novyY][novyX] = '.';  // porazena prisera zmizne z mapy
    }

    hrac->x = novyX;
    hrac->y = novyY;

    // za kazdy krok sa hrac trochu vylieci (+1 hp)
    if (hrac->hp < hrac->hpMax) {
        hrac->hp++;
    }

    return HRA_POKRACUJE;
}

// Nova hra

// pripravi mapu a hraca na zaciatok hry
void novaHra(char mapa[][STLPCE + 1], struct Hrac *hrac) {
    // skopirujem povodnu mapu, lebo pocas hry sa mapa meni
    for (int i = 0; i < RIADKY; i++) {
        strcpy(mapa[i], POVODNA_MAPA[i]);
    }

    printf("\nAko sa vola tvoj hrdina? ");
    precitajRiadok(hrac->meno, sizeof(hrac->meno));
    if (strlen(hrac->meno) == 0) {
        strcpy(hrac->meno, "Hrdina");
    }

    printf("\nVyber si povolanie:\n");
    printf("[1] Bojovnik - HP 60, Utok  9, Obrana 4\n");
    printf("[2] Mag      - HP 50, Utok 12, Obrana 3\n");
    printf("[3] Zlodej   - HP 50, Utok  8, Obrana 6\n");

    int volba = vyberMoznost(3);

    if (volba == 1) {
        hrac->profesia = FIGHTER;
        hrac->hpMax = 60;
        hrac->utok = 9;
        hrac->obrana = 4;
    } else if (volba == 2) {
        hrac->profesia = MAGE;
        hrac->hpMax = 50;
        hrac->utok = 12;
        hrac->obrana = 3;
    } else {
        hrac->profesia = THIEF;
        hrac->hpMax = 50;
        hrac->utok = 8;
        hrac->obrana = 6;
    }

    hrac->hp = hrac->hpMax;
    hrac->level = 1;
    hrac->xp = 0;
    hrac->x = 1;  // hrac zacina v lavom hornom rohu mapy
    hrac->y = 1;
    hrac->lektvary = POCET_LEKTVAROV;

    printf("\n%s sa prebudil uprostred zacarovaneho lesa.\n", hrac->meno);
    printf("Z lesa ta pusti az vtedy, ked porazis vsetky prisery.\n");
    printf("Na konci caka Lesny duch - bez 5. levelu nemas sancu.\n");
    pockajNaKlaves();
}

// Main hlavna funkcia, odtialto sa hra spusta

int main(void) {
    char mapa[RIADKY][STLPCE + 1];
    struct Hrac hrac;

    srand(time(NULL));  // aby boli nahodne cisla pri kazdej hre ine

    printf("==================================\n");
    printf("         ZACAROVANY LES\n");
    printf("==================================\n");
    printf("[1] Nova hra\n");
    printf("[2] Koniec\n");

    if (vyberMoznost(2) == 2) {
        return 0;
    }
    novaHra(mapa, &hrac);

    // hlavny cyklus hry, opakuje sa az kym hrac nevyhra, nezomrie alebo neodide
    while (1) {
        vymazObrazovku();
        vypisMapu(mapa, &hrac);
        vypisStatistiky(&hrac);
        printf("  Zostava priser: %d\n", pocetPriser(mapa));
        printf("\n[w/a/s/d] pohyb   [q] koniec\n");

        char prikaz = precitajZnak();
        enum StavHry stav = HRA_POKRACUJE;

        // pohyb podla klavesy (w hore, s dole, a dolava, d doprava)
        if (prikaz == 'w' || prikaz == 'W') {
            stav = pohniHraca(mapa, &hrac, 0, -1);
        } else if (prikaz == 's' || prikaz == 'S') {
            stav = pohniHraca(mapa, &hrac, 0, 1);
        } else if (prikaz == 'a' || prikaz == 'A') {
            stav = pohniHraca(mapa, &hrac, -1, 0);
        } else if (prikaz == 'd' || prikaz == 'D') {
            stav = pohniHraca(mapa, &hrac, 1, 0);
        } else if (prikaz == 'q' || prikaz == 'Q') {
            printf("Dovidenia!\n");
            return 0;
        }

        if (stav == HRA_PREHRA) {
            printf("\n========== GAME OVER ==========\n");
            printf("Les si ta navzdy nechal. Skus to znova od zaciatku.\n");
            pockajNaKlaves();
            return 0;
        }
        if (stav == HRA_VYHRA) {
            printf("\n=========== VYHRA! ===========\n");
            printf("%s porazil vsetky prisery a vysiel zo zacarovaneho lesa!\n", hrac.meno);
            vypisStatistiky(&hrac);
            pockajNaKlaves();
            return 0;
        }
    }
}
