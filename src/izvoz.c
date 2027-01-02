#include "izvoz.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void ocistiBafer(void)
{
    int c;
    while ((c = getchar()) != '\n' && c != EOF) {
    }
}

static void ukloniNoviRed(char *s)
{
    if (s == NULL) {
        return;
    }
    s[strcspn(s, "\r\n")] = '\0';
}

static int sadrziPodstringBezRazlike(const char *sadrzaj, const char *trazeno)
{
    if (trazeno == NULL || trazeno[0] == '\0') {
        return 1;
    }
    if (sadrzaj == NULL) {
        return 0;
    }

    size_t nS = strlen(sadrzaj);
    size_t nT = strlen(trazeno);
    if (nT > nS) {
        return 0;
    }

    for (size_t i = 0; i <= nS - nT; i++) {
        size_t j = 0;
        while (j < nT &&
               tolower((unsigned char)sadrzaj[i + j]) ==
                   tolower((unsigned char)trazeno[j])) {
            j++;
        }
        if (j == nT) {
            return 1;
        }
    }
    return 0;
}

static int uporediCijenuUzlazno(const void *a, const void *b)
{
    const Kanal *ka = (const Kanal *)a;
    const Kanal *kb = (const Kanal *)b;

    if (ka->cijenaKlika < kb->cijenaKlika) {
        return -1;
    }
    if (ka->cijenaKlika > kb->cijenaKlika) {
        return 1;
    }
    return strcmp(ka->naziv, kb->naziv);
}

static int uporediCijenuSilazno(const void *a, const void *b)
{
    return -uporediCijenuUzlazno(a, b);
}

static int zapisiIzvoz(const Kanal *stavke,
                       size_t broj,
                       const char *putanja,
                       int csvFormat)
{
    char tmpPutanja[260];
    int n = snprintf(tmpPutanja, sizeof(tmpPutanja), "%s.tmp", putanja);
    if (n < 0 || (size_t)n >= sizeof(tmpPutanja)) {
        printf("Greška: putanja datoteke je predugačka.\n");
        return 0;
    }

    FILE *f = fopen(tmpPutanja, "w");
    if (f == NULL) {
        printf("Greška: nije moguće otvoriti datoteku '%s' za pisanje.\n", tmpPutanja);
        return 0;
    }

    if (csvFormat) {
        fprintf(f, "id;sifra_kanala;naziv;vrsta_medija;ciljna_publika;cijena_feninga;datum;dostupan\n");
        for (size_t i = 0; i < broj; i++) {
            const Kanal *k = &stavke[i];
            fprintf(f, "%d;%d;%s;%s;%s;%ld;%02d.%02d.%04d;%d\n",
                    k->id,
                    k->sifraKanala,
                    k->naziv,
                    k->vrstaMedija,
                    k->ciljnaPublika,
                    k->cijenaKlika,
                    k->datumPrimjene.dan,
                    k->datumPrimjene.mjesec,
                    k->datumPrimjene.godina,
                    k->dostupan);
        }
    } else {
        fprintf(f, "IZVJEŠTAJ: FILTRIRANI KANALI I CJENOVNICI\n");
        fprintf(f, "Ukupno zapisa: %zu\n\n", broj);
        for (size_t i = 0; i < broj; i++) {
            const Kanal *k = &stavke[i];
            fprintf(f, "%zu. [ID %d | Šifra %d] %s (%s) | Publika: %s | Cijena: %ld fen (%.2f KM) | Od: %02d.%02d.%04d | %s\n",
                    i + 1,
                    k->id,
                    k->sifraKanala,
                    k->naziv,
                    k->vrstaMedija,
                    k->ciljnaPublika,
                    k->cijenaKlika,
                    (double)k->cijenaKlika / 100.0,
                    k->datumPrimjene.dan,
                    k->datumPrimjene.mjesec,
                    k->datumPrimjene.godina,
                    k->dostupan ? "Dostupan" : "Povucen");
        }
    }

    if (fclose(f) != 0) {
        remove(tmpPutanja);
        printf("Greška pri zatvaranju datoteke '%s'.\n", tmpPutanja);
        return 0;
    }

    remove(putanja);
    if (rename(tmpPutanja, putanja) != 0) {
        printf("Greška pri zamjeni datoteke '%s'.\n", putanja);
        return 0;
    }

    return 1;
}

void izveziPodatke(Podaci *podaci)
{
    if (podaci == NULL) {
        printf("\nGreška: nema učitanih podataka za izvoz.\n");
        return;
    }

    const ListaKanala *lista = &podaci->kanali;
    if (lista->niz == NULL || lista->broj == 0) {
        printf("\nNema kanala za izvoz.\n");
        return;
    }

    int format = 1;
    int samoDostupni = 0;
    int sortSmjer = 1; /* 0 = bez sortiranja, 1 = cijena uzlazno, 2 = cijena silazno */
    char publika[128] = "";
    char bazaNaziva[128] = "";
    char izlaznaPutanja[220] = "";

    printf("\n--- IZVOZ FILTRIRANIH PODATAKA ---\n");
    printf("1. TXT izvještaj\n");
    printf("2. CSV tabela\n");
    printf("0. Nazad\n");
    printf("Izbor: ");
    if (scanf("%d", &format) != 1) {
        ocistiBafer();
        printf("Neispravan unos.\n");
        return;
    }
    ocistiBafer();

    if (format == 0) {
        return;
    }
    if (format != 1 && format != 2) {
        printf("Nepoznata opcija.\n");
        return;
    }

    printf("Filter ciljne publike (Enter za sve): ");
    if (fgets(publika, sizeof(publika), stdin) != NULL) {
        ukloniNoviRed(publika);
    }

    printf("Samo dostupni kanali? (1 = da, 0 = svi): ");
    if (scanf("%d", &samoDostupni) != 1) {
        ocistiBafer();
        samoDostupni = 0;
    } else {
        ocistiBafer();
    }

    printf("Sortiranje po cijeni (0 = bez, 1 = uzlazno, 2 = silazno): ");
    if (scanf("%d", &sortSmjer) != 1) {
        ocistiBafer();
        sortSmjer = 0;
    } else {
        ocistiBafer();
    }

    printf("Naziv datoteke bez ekstenzije (Enter za podaci/izvoz_kanali): ");
    if (fgets(bazaNaziva, sizeof(bazaNaziva), stdin) != NULL) {
        ukloniNoviRed(bazaNaziva);
    }
    if (bazaNaziva[0] == '\0') {
        snprintf(bazaNaziva, sizeof(bazaNaziva), "podaci/izvoz_kanali");
    }

    const char *ekstenzija = (format == 2) ? ".csv" : ".txt";
    snprintf(izlaznaPutanja, sizeof(izlaznaPutanja), "%s%s", bazaNaziva, ekstenzija);

    Kanal *filtrirano = (Kanal *)malloc(lista->broj * sizeof(Kanal));
    if (filtrirano == NULL) {
        printf("Greška: nedovoljno memorije za izvoz.\n");
        return;
    }

    size_t brojFiltriranih = 0;
    for (size_t i = 0; i < lista->broj; i++) {
        const Kanal *k = &lista->niz[i];
        if (samoDostupni && !k->dostupan) {
            continue;
        }
        if (!sadrziPodstringBezRazlike(k->ciljnaPublika, publika)) {
            continue;
        }
        filtrirano[brojFiltriranih++] = *k;
    }

    if (brojFiltriranih == 0) {
        free(filtrirano);
        printf("Nema zapisa koji odgovaraju zadanim filterima.\n");
        return;
    }

    if (sortSmjer == 1) {
        qsort(filtrirano, brojFiltriranih, sizeof(Kanal), uporediCijenuUzlazno);
    } else if (sortSmjer == 2) {
        qsort(filtrirano, brojFiltriranih, sizeof(Kanal), uporediCijenuSilazno);
    }

    if (zapisiIzvoz(filtrirano, brojFiltriranih, izlaznaPutanja, format == 2)) {
        printf("Izvezeno %zu zapisa u '%s'.\n", brojFiltriranih, izlaznaPutanja);
    }

    free(filtrirano);
}