#include "izvoz.h"

#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* -------------------- Pomoćne interne funkcije -------------------- */

static void ukloniNoviRed(char *s) {
    if (!s) {
        return;
    }
    size_t len = strlen(s);
    while (len > 0 && (s[len - 1] == '\n' || s[len - 1] == '\r')) {
        s[--len] = '\0';
    }
}

static int sadrziTab(const char *s) {
    if (!s) {
        return 0;
    }
    for (size_t i = 0; s[i] != '\0'; ++i) {
        if (s[i] == '\t') {
            return 1;
        }
    }
    return 0;
}

static int ucitajRed(char *buf, size_t velicina) {
    if (!buf || velicina == 0) {
        return 0;
    }
    if (!fgets(buf, (int)velicina, stdin)) {
        return 0;
    }
    ukloniNoviRed(buf);
    return 1;
}

static int parsirajInt(const char *s, int *out) {
    if (!s || *s == '\0' || !out) {
        return 0;
    }
    errno = 0;
    char *kraj = NULL;
    long val = strtol(s, &kraj, 10);
    if (errno == ERANGE || kraj == s || *kraj != '\0') {
        return 0;
    }
    if (val < INT_MIN || val > INT_MAX) {
        return 0;
    }
    *out = (int)val;
    return 1;
}

static int sadrziPodstringBezRazlike(const char *sadrzaj, const char *trazeno) {
    if (!trazeno || trazeno[0] == '\0') {
        return 1;
    }
    if (!sadrzaj) {
        return 0;
    }

    size_t n1 = strlen(sadrzaj);
    size_t n2 = strlen(trazeno);
    if (n2 > n1) {
        return 0;
    }

    for (size_t i = 0; i <= n1 - n2; ++i) {
        size_t j = 0;
        while (j < n2 &&
               tolower((unsigned char)sadrzaj[i + j]) == tolower((unsigned char)trazeno[j])) {
            ++j;
        }
        if (j == n2) {
            return 1;
        }
    }
    return 0;
}

static int jePrestupna(int godina) {
    return (godina % 4 == 0 && godina % 100 != 0) || (godina % 400 == 0);
}

static int validanDatumIzvoz(Datum d) {
    if (d.godina < 1900 || d.godina > 2100 || d.mjesec < 1 || d.mjesec > 12) {
        return 0;
    }
    static const int dani[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    int maxDan = dani[d.mjesec - 1];
    if (d.mjesec == 2 && jePrestupna(d.godina)) {
        maxDan = 29;
    }
    return d.dan >= 1 && d.dan <= maxDan;
}

static int uporediDatumIzvoz(Datum a, Datum b) {
    if (a.godina != b.godina) {
        return (a.godina < b.godina) ? -1 : 1;
    }
    if (a.mjesec != b.mjesec) {
        return (a.mjesec < b.mjesec) ? -1 : 1;
    }
    if (a.dan != b.dan) {
        return (a.dan < b.dan) ? -1 : 1;
    }
    return 0;
}

static int ucitajDatumIzvoz(Datum *out) {
    char buf[64];
    if (!ucitajRed(buf, sizeof(buf))) {
        return 0;
    }
    char *p1 = strchr(buf, '.');
    if (!p1) {
        return 0;
    }
    *p1 = '\0';
    char *p2 = strchr(p1 + 1, '.');
    if (!p2) {
        return 0;
    }
    *p2 = '\0';

    Datum d;
    if (!parsirajInt(buf, &d.dan) ||
        !parsirajInt(p1 + 1, &d.mjesec) ||
        !parsirajInt(p2 + 1, &d.godina)) {
        return 0;
    }
    if (!validanDatumIzvoz(d)) {
        return 0;
    }
    *out = d;
    return 1;
}

static int porediKanalIzvoz(const void *a, const void *b) {
    const Kanal *ka = (const Kanal *)a;
    const Kanal *kb = (const Kanal *)b;
    if (ka->cijenaKlika < kb->cijenaKlika) {
        return -1;
    }
    if (ka->cijenaKlika > kb->cijenaKlika) {
        return 1;
    }
    int cmpDatum = uporediDatumIzvoz(ka->datumPrimjene, kb->datumPrimjene);
    if (cmpDatum != 0) {
        return cmpDatum;
    }
    return strcmp(ka->naziv, kb->naziv);
}

static int potvrdiIzvoz(const char *putanja) {
    char buf[32];
    printf("Izvesti podatke u datoteku '%s'? (d/n, o za odustajanje): ", putanja);
    if (!ucitajRed(buf, sizeof(buf))) {
        return 0;
    }
    if (buf[1] == '\0') {
        char c = (char)tolower((unsigned char)buf[0]);
        if (c == 'd') {
            return 1;
        }
        if (c == 'n' || c == 'o') {
            return 0;
        }
    }
    return 0;
}

/* -------------------- Funkcije izvoza -------------------- */

int izveziKanaleUFajl(const Podaci *podaci, const char *putanja,
                      const char *ciljnaPublika, int samoDostupni,
                      int sortirajPoCijeni) {
    if (!podaci || !putanja || putanja[0] == '\0' || sadrziTab(putanja)) {
        return 0;
    }

    const ListaKanala *lista = &podaci->kanali;
    Kanal *kopija = NULL;
    size_t broj = 0;

    if (lista->broj > 0) {
        kopija = (Kanal *)malloc(lista->broj * sizeof(Kanal));
        if (!kopija) {
            return 0;
        }
        for (size_t i = 0; i < lista->broj; ++i) {
            const Kanal *k = &lista->niz[i];
            if (samoDostupni && !k->dostupan) {
                continue;
            }
            if (!sadrziPodstringBezRazlike(k->ciljnaPublika, ciljnaPublika)) {
                continue;
            }
            kopija[broj++] = *k;
        }
    }

    if (sortirajPoCijeni && broj > 1) {
        qsort(kopija, broj, sizeof(Kanal), porediKanalIzvoz);
    }

    char privremena[300];
    snprintf(privremena, sizeof(privremena), "%s.tmp", putanja);

    FILE *f = fopen(privremena, "w");
    if (!f) {
        free(kopija);
        return 0;
    }

    fprintf(f, "id\tsifraKanala\tnaziv\tvrstaMedija\tciljnaPublika\t"
               "cijenaKlika\tdan\tmjesec\tgodina\tdostupan\n");
    for (size_t i = 0; i < broj; ++i) {
        const Kanal *k = &kopija[i];
        fprintf(f, "%d\t%d\t%s\t%s\t%s\t%ld\t%d\t%d\t%d\t%d\n",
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

    int greska = ferror(f) || fclose(f) != 0;
    free(kopija);
    if (greska) {
        remove(privremena);
        return 0;
    }

    remove(putanja);
    return rename(privremena, putanja) == 0;
}

int izveziOglaseUFajl(const Podaci *podaci, const char *putanja,
                      int kampanjaId, int sifraKanala, int samoAktivni) {
    if (!podaci || !putanja || putanja[0] == '\0' || sadrziTab(putanja)) {
        return 0;
    }

    char privremena[300];
    snprintf(privremena, sizeof(privremena), "%s.tmp", putanja);

    FILE *f = fopen(privremena, "w");
    if (!f) {
        return 0;
    }

    fprintf(f, "id\tkampanjaId\tsifraKanala\tnaslov\t"
               "pocDan\tpocMj\tpocGod\tkrajDan\tkrajMj\tkrajGod\t"
               "cijenaKlika\tlimit\tstanje\n");

    for (size_t i = 0; i < podaci->oglasi.broj; ++i) {
        const Oglas *o = &podaci->oglasi.niz[i];
        if (kampanjaId > 0 && o->kampanjaId != kampanjaId) {
            continue;
        }
        if (sifraKanala > 0 && o->sifraKanala != sifraKanala) {
            continue;
        }
        if (samoAktivni && o->stanje != OGLAS_AKTIVAN) {
            continue;
        }
        fprintf(f, "%d\t%d\t%d\t%s\t%d\t%d\t%d\t%d\t%d\t%d\t%ld\t%ld\t%d\n",
                o->id, o->kampanjaId, o->sifraKanala, o->naslov,
                o->pocetak.dan, o->pocetak.mjesec, o->pocetak.godina,
                o->kraj.dan, o->kraj.mjesec, o->kraj.godina,
                o->cijenaKlika, o->limit, (int)o->stanje);
    }

    if (ferror(f) || fclose(f) != 0) {
        remove(privremena);
        return 0;
    }

    remove(putanja);
    return rename(privremena, putanja) == 0;
}

int izveziUcinakUFajl(const Podaci *podaci, const char *putanja,
                      int oglasId, Datum odDatuma, Datum doDatuma) {
    if (!podaci || !putanja || putanja[0] == '\0' || sadrziTab(putanja)) {
        return 0;
    }
    if (!validanDatumIzvoz(odDatuma) || !validanDatumIzvoz(doDatuma) ||
        uporediDatumIzvoz(odDatuma, doDatuma) > 0) {
        return 0;
    }

    char privremena[300];
    snprintf(privremena, sizeof(privremena), "%s.tmp", putanja);

    FILE *f = fopen(privremena, "w");
    if (!f) {
        return 0;
    }

    fprintf(f, "id\toglasId\tdan\tmjesec\tgodina\t"
               "prikazi\tklikovi\tkupovine\tprihod\tnapomena\n");

    for (size_t i = 0; i < podaci->ucinci.broj; ++i) {
        const Ucinak *u = &podaci->ucinci.niz[i];
        if (oglasId > 0 && u->oglasId != oglasId) {
            continue;
        }
        if (uporediDatumIzvoz(u->datum, odDatuma) < 0 ||
            uporediDatumIzvoz(u->datum, doDatuma) > 0) {
            continue;
        }
        fprintf(f, "%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%ld\t%s\n",
                u->id, u->oglasId,
                u->datum.dan, u->datum.mjesec, u->datum.godina,
                u->prikazi, u->klikovi, u->kupovine, u->prihod, u->napomena);
    }

    if (ferror(f) || fclose(f) != 0) {
        remove(privremena);
        return 0;
    }

    remove(putanja);
    return rename(privremena, putanja) == 0;
}

int izveziZbirniPregledUFajl(const Podaci *podaci, const char *putanja) {
    if (!podaci || !putanja || putanja[0] == '\0' || sadrziTab(putanja)) {
        return 0;
    }

    long ukupnoUgovora = 0;
    for (size_t i = 0; i < podaci->klijenti.broj; ++i) {
        ukupnoUgovora += podaci->klijenti.niz[i].vrijednost;
    }

    long ukupnoBudzeta = 0;
    for (size_t i = 0; i < podaci->kampanje.broj; ++i) {
        ukupnoBudzeta += podaci->kampanje.niz[i].budzet;
    }

    long ukupnoLimita = 0;
    for (size_t i = 0; i < podaci->oglasi.broj; ++i) {
        if (podaci->oglasi.niz[i].stanje != OGLAS_OTKAZAN) {
            ukupnoLimita += podaci->oglasi.niz[i].limit;
        }
    }

    long ukupnoPrihoda = 0;
    int ukupnoKlikova = 0;
    int ukupnoKupovina = 0;
    for (size_t i = 0; i < podaci->ucinci.broj; ++i) {
        ukupnoPrihoda += podaci->ucinci.niz[i].prihod;
        ukupnoKlikova += podaci->ucinci.niz[i].klikovi;
        ukupnoKupovina += podaci->ucinci.niz[i].kupovine;
    }

    char privremena[300];
    snprintf(privremena, sizeof(privremena), "%s.tmp", putanja);

    FILE *f = fopen(privremena, "w");
    if (!f) {
        return 0;
    }

    fprintf(f, "stavka\tvrijednost_feninga_ili_broj\n");
    fprintf(f, "broj_klijenata\t%zu\n", podaci->klijenti.broj);
    fprintf(f, "ukupno_ugovori_feninga\t%ld\n", ukupnoUgovora);
    fprintf(f, "broj_kampanja\t%zu\n", podaci->kampanje.broj);
    fprintf(f, "ukupno_budzeti_feninga\t%ld\n", ukupnoBudzeta);
    fprintf(f, "broj_kanala\t%zu\n", podaci->kanali.broj);
    fprintf(f, "broj_oglasa\t%zu\n", podaci->oglasi.broj);
    fprintf(f, "ukupno_limiti_bez_otkazanih_feninga\t%ld\n", ukupnoLimita);
    fprintf(f, "ukupno_klikova\t%d\n", ukupnoKlikova);
    fprintf(f, "ukupno_kupovina\t%d\n", ukupnoKupovina);
    fprintf(f, "ukupno_prihod_feninga\t%ld\n", ukupnoPrihoda);

    if (ferror(f) || fclose(f) != 0) {
        remove(privremena);
        return 0;
    }

    remove(putanja);
    return rename(privremena, putanja) == 0;
}

/* -------------------- Interaktivni izvoz (opcija 7) -------------------- */

void izveziPodatke(Podaci *podaci) {
    if (!podaci) {
        return;
    }

    char buf[DUZINA_TEKSTA];
    int izbor = -1;

    while (izbor != 0) {
        printf("\n=== IZVOZ FILTRIRANIH PODATAKA ===\n");
        printf("1. Izvezi kanale (filter po publici, dostupnost, sort po cijeni)\n");
        printf("2. Izvezi oglase (filter po kampanji, kanalu, aktivni)\n");
        printf("3. Izvezi dnevni učinak (filter po oglasu i periodu)\n");
        printf("4. Izvezi zbirni pregled\n");
        printf("0. Nazad na glavni meni\n");
        printf("Izbor: ");

        if (!ucitajRed(buf, sizeof(buf)) || !parsirajInt(buf, &izbor)) {
            printf("Neispravan izbor.\n");
            izbor = -1;
            continue;
        }

        if (izbor == 0) {
            return;
        }

        char putanja[DUZINA_TEKSTA];
        printf("Naziv/putanja izlazne datoteke (npr. podaci/izvoz_kanali.txt): ");
        if (!ucitajRed(putanja, sizeof(putanja)) || putanja[0] == '\0' || sadrziTab(putanja)) {
            printf("Neispravna putanja.\n");
            continue;
        }

        if (!potvrdiIzvoz(putanja)) {
            printf("Izvoz otkazan.\n");
            continue;
        }

        int ok = 0;
        switch (izbor) {
            case 1: {
                char publika[DUZINA_TEKSTA];
                int samoDostupni = 0;
                int sortiraj = 0;
                printf("Ciljna publika (prazno za sve): ");
                if (!ucitajRed(publika, sizeof(publika)) || sadrziTab(publika)) {
                    printf("Neispravan filter.\n");
                    break;
                }
                printf("Samo dostupni (1/0): ");
                if (!ucitajRed(buf, sizeof(buf)) || !parsirajInt(buf, &samoDostupni)) {
                    break;
                }
                printf("Sortiraj po cijeni uzlazno (1/0): ");
                if (!ucitajRed(buf, sizeof(buf)) || !parsirajInt(buf, &sortiraj)) {
                    break;
                }
                ok = izveziKanaleUFajl(podaci, putanja, publika, samoDostupni, sortiraj);
                break;
            }
            case 2: {
                int kampanjaId = 0, sifraKanala = 0, samoAktivni = 0;
                printf("ID kampanje (0 za sve): ");
                if (!ucitajRed(buf, sizeof(buf)) || !parsirajInt(buf, &kampanjaId)) break;
                printf("Šifra kanala (0 za sve): ");
                if (!ucitajRed(buf, sizeof(buf)) || !parsirajInt(buf, &sifraKanala)) break;
                printf("Samo aktivni oglasi (1/0): ");
                if (!ucitajRed(buf, sizeof(buf)) || !parsirajInt(buf, &samoAktivni)) break;
                ok = izveziOglaseUFajl(podaci, putanja, kampanjaId, sifraKanala, samoAktivni);
                break;
            }
            case 3: {
                int oglasId = 0;
                Datum odD, doD;
                printf("ID oglasa (0 za sve): ");
                if (!ucitajRed(buf, sizeof(buf)) || !parsirajInt(buf, &oglasId)) break;
                printf("Datum od (DD.MM.GGGG): ");
                if (!ucitajDatumIzvoz(&odD)) {
                    printf("Neispravan datum.\n");
                    break;
                }
                printf("Datum do (DD.MM.GGGG): ");
                if (!ucitajDatumIzvoz(&doD)) {
                    printf("Neispravan datum.\n");
                    break;
                }
                ok = izveziUcinakUFajl(podaci, putanja, oglasId, odD, doD);
                break;
            }
            case 4:
                ok = izveziZbirniPregledUFajl(podaci, putanja);
                break;
            default:
                printf("Nepostojeća opcija.\n");
                continue;
        }

        if (ok) {
            printf("Izvoz je uspješno završen (%s).\n", putanja);
        } else {
            printf("Greška pri izvozu (provjerite mapu/putanju i podatke; postojeće stanje nije narušeno).\n");
        }
    }
}
