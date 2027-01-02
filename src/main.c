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

        /* Za unos broja koristimo zajedničku funkciju iz unos.h umjesto da
         * sami ponovo pišemo čitanje i provjeru broja. Ako ulaz završi
         * (npr. Ctrl+D), unesiBroj vrati 0 i mi se ponašamo kao da je
         * korisnik izabrao izlaz. */
        if (!unesiBroj("Izbor", 0, 8, &izbor)) {
            izbor = 0;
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
