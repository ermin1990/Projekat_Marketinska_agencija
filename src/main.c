#include <errno.h>
#include <limits.h>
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

#define DUZINA_REDA 64
#define POGRESAN_IZBOR (-1)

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

/* Privremeno rješenje dok ne budu gotove zajedničke funkcije za unos.
 * Kraj ulaza (npr. Ctrl+D) tretiramo kao izlaz iz programa. */
static int procitajIzbor(void)
{
    char red[DUZINA_REDA];

    if (fgets(red, sizeof red, stdin) == NULL) {
        return 0;
    }

    if (strchr(red, '\n') == NULL) {
        int znak;
        int imaViska = 0;
        while ((znak = getchar()) != '\n' && znak != EOF) {
            imaViska = 1;
        }
        if (imaViska) {
            return POGRESAN_IZBOR;
        }
    }

    red[strcspn(red, "\r\n")] = '\0';

    char *kraj = NULL;
    errno = 0;
    long broj = strtol(red, &kraj, 10);

    if (kraj == red || *kraj != '\0' || errno == ERANGE ||
        broj < 0 || broj > INT_MAX) {
        return POGRESAN_IZBOR;
    }
    return (int)broj;
}

int main(void)
{
    int izbor;

    do {
        prikaziGlavniMeni();
        izbor = procitajIzbor();

        switch (izbor) {
        case 1:
            meniKlijenti();
            break;
        case 2:
            meniKampanje();
            break;
        case 3:
            meniKanali();
            break;
        case 4:
            meniOglasi();
            break;
        case 5:
            meniUcinak();
            break;
        case 6:
            prikaziIzvjestaj();
            break;
        case 7:
            izveziPodatke();
            break;
        case 8:
            provjeriDatoteke();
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
