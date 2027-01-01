/* Zajedničko učitavanje, spasavanje i oslobađanje svih podataka.
 * Zadužena osoba: Ermin Selimović (zadatak #4).
 *
 * Podaci se čuvaju u mapi "podaci", u datotekama s poljima odvojenim
 * tabulatorom. Prvi red je zaglavlje s nazivima polja. Izmjene se prvo
 * upisuju u privremenu datoteku: ako spasavanje ne uspije, ostaje
 * prethodno stanje. */

#include "datoteke.h"
#include "kampanja.h"
#include "kanal.h"
#include "klijent.h"
#include "oglas.h"
#include "ucinak.h"

#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#ifdef _WIN32
#include <direct.h>
#else
#include <sys/stat.h>
#endif

/* Pravi mapu podaci ako ne postoji. Radi i na Windowsu i na macOS/Linuxu.
 * Vraća 1 ako mapa postoji ili je napravljena. */
static int napraviMapuPodaci(void)
{
#ifdef _WIN32
    int rezultat = _mkdir("podaci");
#else
    int rezultat = mkdir("podaci", 0755);
#endif
    if (rezultat != 0 && errno != EEXIST) {
        printf("Greska: ne mogu napraviti mapu podaci.\n");
        return 0;
    }
    return 1;
}

/* Učitava sve zapise. Vraća 1 ako su sve datoteke učitane. */
int ucitajSve(Podaci *podaci)
{
    int uspjelo = 1;

    if (!napraviMapuPodaci()) {
        return 0;
    }

    if (!ucitajKlijente(&podaci->klijenti, "podaci/klijent.txt")) {
        uspjelo = 0;
    }
    if (!ucitajKampanje(&podaci->kampanje, "podaci/kampanja.txt")) {
        uspjelo = 0;
    }
    if (!ucitajKanale(&podaci->kanali, "podaci/kanal.txt")) {
        uspjelo = 0;
    }
    if (!ucitajOglase(&podaci->oglasi, "podaci/oglas.txt")) {
        uspjelo = 0;
    }
    if (!ucitajUcinke(&podaci->ucinci, "podaci/ucinak.txt")) {
        uspjelo = 0;
    }

    return uspjelo;
}

/* Sprema sve zapise. Ako je sve spaseno, briše oznaku o izmjenama.
 * Vraća 1 ako je sve spaseno. */
int sacuvajSve(Podaci *podaci)
{
    int uspjelo = 1;

    if (!sacuvajKlijente(&podaci->klijenti, "podaci/klijent.txt")) {
        uspjelo = 0;
    }
    if (!sacuvajKampanje(&podaci->kampanje, "podaci/kampanja.txt")) {
        uspjelo = 0;
    }
    if (!sacuvajKanale(&podaci->kanali, "podaci/kanal.txt")) {
        uspjelo = 0;
    }
    if (!sacuvajOglase(&podaci->oglasi, "podaci/oglas.txt")) {
        uspjelo = 0;
    }
    if (!sacuvajUcinke(&podaci->ucinci, "podaci/ucinak.txt")) {
        uspjelo = 0;
    }

    if (uspjelo) {
        podaci->imaIzmjena = 0;
    }
    return uspjelo;
}

/* Oslobađa svu dinamički zauzetu memoriju i nulira nizove. */
void oslobodiSve(Podaci *podaci)
{
    free(podaci->klijenti.niz);
    podaci->klijenti.niz = NULL;
    podaci->klijenti.broj = 0;
    podaci->klijenti.kapacitet = 0;

    free(podaci->kampanje.niz);
    podaci->kampanje.niz = NULL;
    podaci->kampanje.broj = 0;
    podaci->kampanje.kapacitet = 0;

    free(podaci->kanali.niz);
    podaci->kanali.niz = NULL;
    podaci->kanali.broj = 0;
    podaci->kanali.kapacitet = 0;

    free(podaci->oglasi.niz);
    podaci->oglasi.niz = NULL;
    podaci->oglasi.broj = 0;
    podaci->oglasi.kapacitet = 0;

    free(podaci->ucinci.niz);
    podaci->ucinci.niz = NULL;
    podaci->ucinci.broj = 0;
    podaci->ucinci.kapacitet = 0;

    podaci->imaIzmjena = 0;
}
