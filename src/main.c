#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "izvjestaj.h"
#include "izvoz.h"
#include "kampanja.h"
#include "kanal.h"
#include "klijent.h"
#include "oglas.h"
#include "provjera.h"
#include "ucinak.h"
#include "zajednicko.h"

#define DUZINA_REDA 100

static void prikaziGlavniMeni(void)
{
    printf("\n=== MARKETINŠKA AGENCIJA ===\n");
    printf("1. Klijenti i ugovori\n");
    printf("2. Kampanje i budžeti\n");
    printf("3. Kanali i cjenovnici\n");
    printf("4. Oglasi i plan objava\n");
    printf("5. Dnevni učinak oglasa\n");
    printf("6. Zajednički izvještaj\n");
    printf("7. Izvoz podataka\n");
    printf("8. Provjera datoteka\n");
    printf("0. Izlaz\n");
    printf("Izbor > ");
    fflush(stdout);
}

/* Vraća izbor od 0 do 8 ili -1 ako unos nije ispravan.
 * Kasnije ćemo ovdje koristiti funkciju unesiBroj. */
static int procitajIzbor(void)
{
    char red[DUZINA_REDA];
    char *kraj;
    long broj;

    if (fgets(red, sizeof(red), stdin) == NULL) {
        return 0; /* nema više unosa, pa izlazimo iz programa */
    }

    /* Ako je red predug, preskačemo ostatak. */
    if (strchr(red, '\n') == NULL) {
        int znak = getchar();
        while (znak != '\n' && znak != EOF) {
            znak = getchar();
        }
        return -1;
    }

    broj = strtol(red, &kraj, 10);

    /* Nije unesen broj ili iza broja ima još znakova. */
    if (kraj == red || (*kraj != '\n' && *kraj != '\r')) {
        return -1;
    }
    if (broj < 0 || broj > 8) {
        return -1;
    }
    return (int)broj;
}

int main(void)
{
    Podaci podaci = {0}; /* na početku su sve liste prazne */
    int izbor;

    do {
        prikaziGlavniMeni();
        izbor = procitajIzbor();

        switch (izbor) {
        case 1:
            meniKlijenti(&podaci);
            break;
        case 2:
            meniKampanje(&podaci);
            break;
        case 3:
            meniKanali(&podaci);
            break;
        case 4:
            meniOglasi(&podaci);
            break;
        case 5:
            meniUcinak(&podaci);
            break;
        case 6:
            prikaziIzvjestaj(&podaci);
            break;
        case 7:
            izveziPodatke(&podaci);
            break;
        case 8:
            provjeriDatoteke(&podaci);
            break;
        case 0:
            printf("\nDoviđenja!\n");
            break;
        default:
            printf("\nTa opcija ne postoji. Unesite broj od 0 do 8.\n");
            break;
        }
    } while (izbor != 0);

    return 0;
}
