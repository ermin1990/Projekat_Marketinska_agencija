#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "izvjestaj.h"
#include "izvoz.h"
#include "datoteke.h"
#include "kampanja.h"
#include "kanal.h"
#include "klijent.h"
#include "oglas.h"
#include "provjera.h"
#include "ucinak.h"
#include "unos.h"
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

static int procitajIzbor(void)
{
    char red[DUZINA_REDA];
    char *kraj;
    long broj;

    if (fgets(red, sizeof(red), stdin) == NULL) {
        return -2; /* kraj ulaza */
    }

    if (strchr(red, '\n') == NULL) {
        int znak = getchar();
        while (znak != '\n' && znak != EOF) {
            znak = getchar();
        }
        return -1;
    }

    broj = strtol(red, &kraj, 10);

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
    Podaci podaci = {0};
    int izbor;

    if (!ucitajSve(&podaci)) {
        printf("Nastavljam s dijelom podataka koji je uspjesno ucitan.\n");
    }

    do {
        prikaziGlavniMeni();
        izbor = procitajIzbor();

        /* Kraj ulaza: pokušavamo spasiti izmjene, a zatim izlazimo. */
        if (izbor == -2) {
            if (podaci.imaIzmjena && !sacuvajSve(&podaci)) {
                printf("Greska: nije sve spaseno prije izlaza.\n");
            }
            oslobodiSve(&podaci);
            printf("\nDoviđenja!\n");
            return 0;
        }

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
            if (podaci.imaIzmjena) {
                if (potvrdi("Ima nespremljenih izmjena. Spremiti prije izlaza")) {
                    if (!sacuvajSve(&podaci)) {
                        printf("Spremanje nije uspjelo.\n");
                    }
                }
                /* Odustajanje: ako korisnik ne zeli ni spremiti ni izgubiti
                 * izmjene, ostaje u programu. */
                if (podaci.imaIzmjena &&
                    !potvrdi("Izaci bez spremanja izmjena")) {
                    izbor = -1;
                    break;
                }
            }
            oslobodiSve(&podaci);
            printf("\nDoviđenja!\n");
            break;
        default:
            printf("\nTa opcija ne postoji. Unesite broj od 0 do 8.\n");
            break;
        }
    } while (izbor != 0);

    return 0;
}
