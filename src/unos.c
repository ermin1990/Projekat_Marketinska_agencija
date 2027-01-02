/* Zajedničke funkcije za unos iz unos.h.
 *
 * PRIVREMENO: ovo je obično zaduženje Damira Kanića (zadatak #3), ali
 * program bez ovoga ne može ni da se poveže. Ermin je napisao radnu
 * verziju da bi ostali mogli raditi; Damir je može preuzeti ili zamijeniti
 * svojom, uz poštovanje naziva i parametara iz unos.h.
 */

#include "unos.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

#define DUZINA_REDA 256

/* Najveći iznos u feningima: 999 999 999,99 KM. */
#define NAJVECI_IZNOS 99999999999L

/* Čita jedan red s ulaza. Vraća 1 ako je red pročitan, 0 na kraju ulaza. */
static int procitajRed(char *red, int duzina)
{
    printf("> ");
    fflush(stdout);

    if (fgets(red, duzina, stdin) == NULL) {
        return 0;
    }

    if (strchr(red, '\n') == NULL) {
        /* Predug unos: odbaci ostatak reda da ne ostaje u međuspremniku. */
        int znak = getchar();
        while (znak != '\n' && znak != EOF) {
            znak = getchar();
        }
    } else {
        *strchr(red, '\n') = '\0';
    }
    return 1;
}

/* Provjerava postoji li datum. Vraća 1 ako postoji. */
static int prestupnaGodina(int godina)
{
    return (godina % 4 == 0 && godina % 100 != 0) || godina % 400 == 0;
}

int datumPostoji(Datum datum)
{
    static const int dana[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    int granica;

    if (datum.godina < 1900 || datum.godina > 2100) {
        return 0;
    }
    if (datum.mjesec < 1 || datum.mjesec > 12) {
        return 0;
    }
    granica = dana[datum.mjesec - 1];
    if (datum.mjesec == 2 && prestupnaGodina(datum.godina)) {
        granica = 29;
    }
    return datum.dan >= 1 && datum.dan <= granica;
}

int uporediDatume(Datum prvi, Datum drugi)
{
    if (prvi.godina != drugi.godina) {
        return prvi.godina < drugi.godina ? -1 : 1;
    }
    if (prvi.mjesec != drugi.mjesec) {
        return prvi.mjesec < drugi.mjesec ? -1 : 1;
    }
    if (prvi.dan != drugi.dan) {
        return prvi.dan < drugi.dan ? -1 : 1;
    }
    return 0;
}

/* Unosi cijeli broj u zadanom rasponu, uz strtol i provjeru viška znakova.
 * Korisnik dobija novu priliku dok ne upiše ispravan broj ili dok ne izađe
 * s ulaza (kraj unosa). */
int unesiBroj(const char *poruka, int najmanji, int najveci, int *broj)
{
    char red[DUZINA_REDA];
    char *kraj;
    long vrijednost;

    for (;;) {
        errno = 0;
        printf("%s (%d - %d): ", poruka, najmanji, najveci);
        if (!procitajRed(red, sizeof(red))) {
            return 0;
        }
        vrijednost = strtol(red, &kraj, 10);
        if (kraj == red || *kraj != '\0' || errno != 0 ||
            vrijednost < najmanji || vrijednost > najveci) {
            printf("Neispravan broj, pokušaj ponovo.\n");
            continue;
        }
        *broj = (int)vrijednost;
        return 1;
    }
}

/* Unosi iznos u KM (dozvoljene su zarez i tačka za feninge) i pretvara ga
 * u feninge kao cijeli broj, bez decimalnih tipova. */
int unesiIznos(const char *poruka, long *feninzi)
{
    char red[DUZINA_REDA];
    char *kraj;
    long cijeli, ostatak;
    int decimale;

    for (;;) {
        printf("%s: ", poruka);
        if (!procitajRed(red, sizeof(red))) {
            return 0;
        }
        /* Zarez pretvaramo u tačku pa oba oblika rade jednako. */
        for (char *p = red; *p != '\0'; p++) {
            if (*p == ',') {
                *p = '.';
            }
        }

        errno = 0;
        cijeli = strtol(red, &kraj, 10);
        ostatak = 0;
        decimale = 0;
        if (kraj == red || errno != 0 || cijeli < 0) {
            printf("Neispravan iznos, pokušaj ponovo.\n");
            continue;
        }
        if (*kraj == '.') {
            kraj++;
            while (*kraj >= '0' && *kraj <= '9' && decimale < 2) {
                ostatak = ostatak * 10 + (*kraj - '0');
                kraj++;
                decimale++;
            }
            while (decimale < 2) {
                ostatak *= 10;
                decimale++;
            }
            if (*kraj != '\0') {
                printf("Neispravan iznos, pokušaj ponovo.\n");
                continue;
            }
        } else if (*kraj != '\0') {
            printf("Neispravan iznos, pokušaj ponovo.\n");
            continue;
        }

        if (cijeli > NAJVECI_IZNOS / 100 ||
            cijeli * 100 + ostatak > NAJVECI_IZNOS) {
            printf("Iznos je prevelik, pokušaj ponovo.\n");
            continue;
        }
        *feninzi = cijeli * 100 + ostatak;
        return 1;
    }
}

/* Unosi tekst: ne smije biti prazan ni sadržavati tabulator. */
int unesiTekst(const char *poruka, char *tekst, int duzina)
{
    char red[DUZINA_REDA];

    for (;;) {
        printf("%s: ", poruka);
        if (!procitajRed(red, sizeof(red))) {
            return 0;
        }
        if (strchr(red, '\t') != NULL) {
            printf("Tekst ne smije sadržavati tabulator.\n");
            continue;
        }
        if (red[0] == '\0') {
            printf("Unos ne smije biti prazan.\n");
            continue;
        }
        if ((int)strlen(red) >= duzina) {
            printf("Unos je predug, najviše %d znakova.\n", duzina - 1);
            continue;
        }
        strcpy(tekst, red);
        return 1;
    }
}

/* Unosi datum u obliku DD.MM.GGGG. uz provjeru da datum zaista postoji. */
int unesiDatum(const char *poruka, Datum *datum)
{
    char red[DUZINA_REDA];
    int dan, mjesec, godina;

    for (;;) {
        printf("%s (DD.MM.GGGG.): ", poruka);
        if (!procitajRed(red, sizeof(red))) {
            return 0;
        }
        if (sscanf(red, "%d.%d.%d.", &dan, &mjesec, &godina) != 3) {
            printf("Datum upišite u obliku DD.MM.GGGG.\n");
            continue;
        }
        datum->dan = dan;
        datum->mjesec = mjesec;
        datum->godina = godina;
        if (!datumPostoji(*datum)) {
            printf("Taj datum ne postoji, pokušaj ponovo.\n");
            continue;
        }
        return 1;
    }
}

/* Traži potvrdu d/n. Vraća 1 za d, 0 za n ili kraj unosa. */
int potvrdi(const char *pitanje)
{
    char red[DUZINA_REDA];

    for (;;) {
        printf("%s (d/n): ", pitanje);
        if (!procitajRed(red, sizeof(red))) {
            return 0;
        }
        if (strcmp(red, "d") == 0 || strcmp(red, "D") == 0) {
            return 1;
        }
        if (strcmp(red, "n") == 0 || strcmp(red, "N") == 0) {
            return 0;
        }
    }
}

/* Ispisuje iznos iz feninga u obliku 1.000,50 KM, kao cijeli broj. */
void ispisiIznos(long feninzi)
{
    long aps = feninzi;

    if (aps < 0) {
        printf("-");
        aps = -aps;
    }
    printf("%ld,%02ld KM", aps / 100, aps % 100);
}

/* Ispisuje datum u jedinstvenom obliku DD.MM.GGGG. */
void ispisiDatum(Datum datum)
{
    printf("%02d.%02d.%04d.", datum.dan, datum.mjesec, datum.godina);
}
