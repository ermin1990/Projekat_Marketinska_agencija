#include "izvjestaj.h"
#include "ucinak.h"
#include "unos.h"
#include "oglas.h"

#include <stdio.h>
#include <stdlib.h>

static const char *nazivKanala(Podaci *podaci, int sifraKanala) {
    int i;
    for (i = 0; i < (int)podaci->kanali.broj; i++) {
        if (podaci->kanali.niz[i].sifraKanala == sifraKanala) {
            return podaci->kanali.niz[i].naziv;
        }
    }
    return "Nepoznat kanal";
}

static int datumUPeriodu(Datum d, Datum od, Datum doDatuma) {
    return uporediDatume(d, od) >= 0 && uporediDatume(d, doDatuma) <= 0;
}

static Datum sljedeciDan(Datum d) {
    Datum novi = d;
    novi.dan++;
    if (!datumPostoji(novi)) {
        novi.dan = 1;
        novi.mjesec++;
        if (novi.mjesec > 12) {
            novi.mjesec = 1;
            novi.godina++;
        }
    }
    return novi;
}

static void detaljOglasaIzvjestaj(Podaci *podaci) {
    int oglasId, i, nadjeno = 0;
    int ukupnoKlikovi = 0, ukupnoPrikazi = 0, ukupnoKupovine = 0;
    long ukupnoTrosak = 0, ukupnoPrihod = 0;
    Oglas *oglas;

    if (!unesiBroj("Unesite ID oglasa: ", 1, 999999, &oglasId)) {
        printf("Neispravan ID.\n");
        return;
    }

    oglas = nadjiOglas(&podaci->oglasi, oglasId);
    if (oglas == NULL) {
        printf("Oglas ne postoji.\n");
        return;
    }

    printf("\n=== Detalj oglasa %d (%s) ===\n", oglas->id, oglas->naslov);
    printf("Kampanja ID: %d\n", oglas->kampanjaId);
    printf("Kanal: %d (%s)\n", oglas->sifraKanala, nazivKanala(podaci, oglas->sifraKanala));
    printf("Cijena klika: "); ispisiIznos(oglas->cijenaKlika);
    printf("\nLimit: ");      ispisiIznos(oglas->limit);
    printf("\n\nDnevni zapisi:\n");

    for (i = 0; i < (int)podaci->ucinci.broj; i++) {
        Ucinak *u = &podaci->ucinci.niz[i];
        if (u->oglasId == oglasId) {
            long trosak = (long)u->klikovi * oglas->cijenaKlika;
            nadjeno = 1;
            ukupnoPrikazi += u->prikazi;
            ukupnoKlikovi += u->klikovi;
            ukupnoKupovine += u->kupovine;
            ukupnoPrihod += u->prihod;
            ukupnoTrosak += trosak;

            printf("- ");
            ispisiDatum(u->datum);
            printf(": prikazi=%d, klikovi=%d, kupovine=%d, prihod=", u->prikazi, u->klikovi, u->kupovine);
            ispisiIznos(u->prihod);
            printf(", trosak=");
            ispisiIznos(trosak);
            printf("\n");
        }
    }

    if (!nadjeno) {
        printf("Nema zapisa za ovaj oglas.\n");
        return;
    }

    printf("\nUKUPNO:\n");
    printf("Prikazi: %d, Klikovi: %d, Kupovine: %d\n", ukupnoPrikazi, ukupnoKlikovi, ukupnoKupovine);
    printf("Trosak: "); ispisiIznos(ukupnoTrosak);
    printf("\nPrihod: "); ispisiIznos(ukupnoPrihod);
    printf("\nRazlika (prihod - trosak): "); ispisiIznos(ukupnoPrihod - ukupnoTrosak);
    printf("\nPreostali limit: "); ispisiIznos(oglas->limit - ukupnoTrosak);
    printf("\n");

    if (ukupnoPrikazi > 0) {
        long stopa = ((long)ukupnoKlikovi * 10000) / ukupnoPrikazi;
        printf("Stopa klikova: %ld.%02ld %%\n", stopa / 100, stopa % 100);
    } else {
        printf("Stopa klikova: nema podataka\n");
    }

    if (ukupnoKupovine > 0) {
        printf("Trosak po kupovini: ");
        ispisiIznos(ukupnoTrosak / ukupnoKupovine);
        printf("\n");
    } else {
        printf("Trosak po kupovini: nema kupovina.\n");
    }
}

static void pregledIzvjestaj(Podaci *podaci) {
    int i, j;

    printf("\n=== Pregled kampanja i oglasa ===\n");
    if (podaci->kampanje.broj == 0) {
        printf("Nema kampanja.\n");
        return;
    }

    for (i = 0; i < (int)podaci->kampanje.broj; i++) {
        Kampanja *kmp = &podaci->kampanje.niz[i];
        long trosakKampanje = 0;

        printf("\nKampanja %d: %s (ugovor %d, budzet: ", kmp->id, kmp->naziv, kmp->ugovorId);
        ispisiIznos(kmp->budzet);
        printf(")\n");

        for (j = 0; j < (int)podaci->oglasi.broj; j++) {
            Oglas *o = &podaci->oglasi.niz[j];
            if (o->kampanjaId == kmp->id) {
                long trosak = trosakOglasa(podaci, o->id);
                trosakKampanje += trosak;

                printf("  Oglas %d (%s), kanal %d, limit ", o->id, o->naslov, o->sifraKanala);
                ispisiIznos(o->limit);
                printf(", potroseno ");
                ispisiIznos(trosak);
                printf(", preostalo ");
                ispisiIznos(o->limit - trosak);
                printf("\n");
            }
        }

        printf("  Ukupan trosak kampanje: ");
        ispisiIznos(trosakKampanje);
        printf("\n");
    }
}

static void rangiranjeKanala(Podaci *podaci) {
    int maxKanala = 100;
    int brojKanala = 0, i, j, k;
    int *sifre, *kupovine;
    long *troskovi;

    if (podaci->oglasi.broj == 0) {
        printf("Nema oglasa za rangiranje.\n");
        return;
    }

    sifre = (int *)malloc(maxKanala * sizeof(int));
    troskovi = (long *)malloc(maxKanala * sizeof(long));
    kupovine = (int *)malloc(maxKanala * sizeof(int));
    if (sifre == NULL || troskovi == NULL || kupovine == NULL) {
        printf("Greska: nema dovoljno memorije.\n");
        free(sifre); free(troskovi); free(kupovine);
        return;
    }

    for (k = 0; k < maxKanala; k++) {
        sifre[k] = 0;
        troskovi[k] = 0;
        kupovine[k] = 0;
    }

    for (i = 0; i < (int)podaci->oglasi.broj; i++) {
        Oglas *o = &podaci->oglasi.niz[i];
        int indeks = -1;

        for (k = 0; k < brojKanala; k++) {
            if (sifre[k] == o->sifraKanala) { indeks = k; break; }
        }
        if (indeks == -1) {
            if (brojKanala >= maxKanala) continue;
            indeks = brojKanala++;
            sifre[indeks] = o->sifraKanala;
        }

        for (j = 0; j < (int)podaci->ucinci.broj; j++) {
            if (podaci->ucinci.niz[j].oglasId == o->id) {
                troskovi[indeks] += (long)podaci->ucinci.niz[j].klikovi * o->cijenaKlika;
                kupovine[indeks] += podaci->ucinci.niz[j].kupovine;
            }
        }
    }

    /* Sortiranje: kanali sa kupovinama prvi, po manjem trosku po kupovini. */
    for (i = 0; i < brojKanala - 1; i++) {
        for (j = 0; j < brojKanala - 1 - i; j++) {
            int zamijeni = 0;
            if (kupovine[j] > 0 && kupovine[j + 1] > 0) {
                long ta = troskovi[j] / kupovine[j];
                long tb = troskovi[j + 1] / kupovine[j + 1];
                if (ta > tb || (ta == tb && kupovine[j] < kupovine[j + 1])) zamijeni = 1;
            } else if (kupovine[j] == 0 && kupovine[j + 1] > 0) {
                zamijeni = 1;
            }

            if (zamijeni) {
                int ts = sifre[j]; long tt = troskovi[j]; int tk = kupovine[j];
                sifre[j] = sifre[j + 1]; troskovi[j] = troskovi[j + 1]; kupovine[j] = kupovine[j + 1];
                sifre[j + 1] = ts; troskovi[j + 1] = tt; kupovine[j + 1] = tk;
            }
        }
    }

    printf("\n=== Rangiranje kanala po trosku po kupovini ===\n");
    printf("Kanali sa kupovinama:\n");
    for (k = 0; k < brojKanala; k++) {
        if (kupovine[k] > 0) {
            printf("- Kanal %d (%s): trosak ", sifre[k], nazivKanala(podaci, sifre[k]));
            ispisiIznos(troskovi[k]);
            printf(", kupovine %d, trosak po kupovini ", kupovine[k]);
            ispisiIznos(troskovi[k] / kupovine[k]);
            printf("\n");
        }
    }

    printf("\nKanali bez kupovina:\n");
    for (k = 0; k < brojKanala; k++) {
        if (kupovine[k] == 0) {
            printf("- Kanal %d (%s): trosak ", sifre[k], nazivKanala(podaci, sifre[k]));
            ispisiIznos(troskovi[k]);
            printf(", kupovine 0, trosak po kupovini: N/A\n");
        }
    }

    free(sifre);
    free(troskovi);
    free(kupovine);
}

static void matricaPotrosnje(Podaci *podaci) {
    Datum od, doDatuma, tmp;
    int brojDana = 0, brojKanala = 0, maxKanala = 100;
    int i, k, d, izbor;
    int *sifre;
    long **matricaTrosak;
    long **matricaKupovine;
    int **imaZapisa;

    printf("\n=== Matrica potrosnje i rezultata ===\n");
    if (!unesiDatum("Pocetni datum (dd.mm.gggg): ", &od)) { printf("Neispravan datum.\n"); return; }
    if (!unesiDatum("Krajnji datum (dd.mm.gggg): ", &doDatuma)) { printf("Neispravan datum.\n"); return; }
    if (uporediDatume(od, doDatuma) > 0) { printf("Pocetni datum je poslije krajnjeg.\n"); return; }

    printf("Prikaz: 1 = trosak (KM), 2 = broj kupovina\n");
    if (!unesiBroj("Izbor: ", 1, 2, &izbor)) { printf("Neispravan izbor.\n"); return; }

    tmp = od;
    while (uporediDatume(tmp, doDatuma) <= 0 && brojDana < 31) {
        brojDana++;
        tmp = sljedeciDan(tmp);
    }
    if (brojDana <= 0) { printf("Period nema dana.\n"); return; }
    if (uporediDatume(tmp, doDatuma) <= 0) { printf("Period je prevelik (maks 31 dan).\n"); return; }

    sifre = (int *)malloc(maxKanala * sizeof(int));
    if (sifre == NULL) { printf("Greska memorije.\n"); return; }

    for (i = 0; i < (int)podaci->oglasi.broj; i++) {
        int s = podaci->oglasi.niz[i].sifraKanala;
        int postoji = 0;
        for (k = 0; k < brojKanala; k++) {
            if (sifre[k] == s) { postoji = 1; break; }
        }
        if (!postoji && brojKanala < maxKanala) {
            sifre[brojKanala++] = s;
        }
    }

    if (brojKanala == 0) {
        printf("Nema kanala/oglasa za matricu.\n");
        free(sifre);
        return;
    }

        matricaTrosak = (long **)malloc(brojKanala * sizeof(long *));
    matricaKupovine = (long **)malloc(brojKanala * sizeof(long *));
    imaZapisa = (int **)malloc(brojKanala * sizeof(int *));
    if (matricaTrosak == NULL || matricaKupovine == NULL || imaZapisa == NULL) {
        printf("Greska memorije.\n");
        free(sifre); free(matricaTrosak); free(matricaKupovine); free(imaZapisa);
        return;
    }

    for (k = 0; k < brojKanala; k++) {
        matricaTrosak[k] = NULL;
        matricaKupovine[k] = NULL;
        imaZapisa[k] = NULL;
    }

    for (k = 0; k < brojKanala; k++) {
        matricaTrosak[k] = (long *)calloc(brojDana, sizeof(long));
        matricaKupovine[k] = (long *)calloc(brojDana, sizeof(long));
        imaZapisa[k] = (int *)calloc(brojDana, sizeof(int));
        if (matricaTrosak[k] == NULL || matricaKupovine[k] == NULL || imaZapisa[k] == NULL) {
            int x;
            printf("Greska memorije.\n");
            for (x = 0; x <= k; x++) {
                free(matricaTrosak[x]);
                free(matricaKupovine[x]);
                free(imaZapisa[x]);
            }
            free(matricaTrosak);
            free(matricaKupovine);
            free(imaZapisa);
            free(sifre);
            return;
        }
    }

    for (i = 0; i < (int)podaci->ucinci.broj; i++) {
        Ucinak *u = &podaci->ucinci.niz[i];
        Oglas *o = nadjiOglas(&podaci->oglasi, u->oglasId);
        int red = -1, kolona = 0;

        if (o == NULL || !datumUPeriodu(u->datum, od, doDatuma)) continue;

        for (k = 0; k < brojKanala; k++) {
            if (sifre[k] == o->sifraKanala) { red = k; break; }
        }
        if (red == -1) continue;

        tmp = od;
        while (uporediDatume(tmp, u->datum) < 0 && kolona < brojDana - 1) {
            tmp = sljedeciDan(tmp);
            kolona++;
        }

        matricaTrosak[red][kolona] += (long)u->klikovi * o->cijenaKlika;
        matricaKupovine[red][kolona] += u->kupovine;
        imaZapisa[red][kolona] = 1;
    }

    printf("\nMatrica (%s)\n", izbor == 1 ? "trosak" : "kupovine");
    printf("'-' = nema zapisa, '0' = unesen je 0\n\n");

    for (k = 0; k < brojKanala; k++) {
        tmp = od;
        printf("Kanal %d (%s):\n", sifre[k], nazivKanala(podaci, sifre[k]));
        for (d = 0; d < brojDana; d++) {
            printf("  ");
            ispisiDatum(tmp);
            printf(" -> ");
            if (imaZapisa[k][d] == 0) {
                printf("-\n");
            } else if (izbor == 1) {
                ispisiIznos(matricaTrosak[k][d]);
                printf("\n");
            } else {
                printf("%ld\n", matricaKupovine[k][d]);
            }
            tmp = sljedeciDan(tmp);
        }
    }

    for (k = 0; k < brojKanala; k++) {
        free(matricaTrosak[k]);
        free(matricaKupovine[k]);
        free(imaZapisa[k]);
    }
    free(matricaTrosak);
    free(matricaKupovine);
    free(imaZapisa);
    free(sifre);
}

void prikaziIzvjestaj(Podaci *podaci) {
    int izbor = -1;

    do {
        printf("\n=== ZBIRNI IZVJESTAJ ===\n");
        printf("1. Pregled kampanja i oglasa\n");
        printf("2. Detalj oglasa (obracun po danima)\n");
        printf("3. Rangiranje kanala po trosku po kupovini\n");
        printf("4. Matrica potrosnje i rezultata\n");
        printf("0. Nazad\n");

        if (!unesiBroj("Izbor: ", 0, 4, &izbor)) {
            printf("Neispravan unos.\n");
            izbor = -1;
           continue;
        }

        switch (izbor) {
            case 1: pregledIzvjestaj(podaci); break;
            case 2: detaljOglasaIzvjestaj(podaci); break;
            case 3: rangiranjeKanala(podaci); break;
            case 4: matricaPotrosnje(podaci); break;
            case 0: break;
            default: printf("Nepostojeca opcija.\n"); break;
        }
    } while (izbor!=0);
}