/* PRIVREMENO: učitavanje i spasavanje kanala je zaduženje Sulja Ćatića
 * (zadatak #7), ali bez ovoga program ne može da se poveže. Ermin je
 * napisao radnu verziju po šablonu kampanje; Suljo je može preuzeti ili
 * zamijeniti svojom. */

#include "kanal.h"
#include "unos.h"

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

static int parsirajLong(const char *s, long *out) {
    if (!s || *s == '\0' || !out) {
        return 0;
    }
    errno = 0;
    char *kraj = NULL;
    long val = strtol(s, &kraj, 10);
    if (errno == ERANGE || kraj == s || *kraj != '\0') {
        return 0;
    }
    *out = val;
    return 1;
}

static int jePrestupna(int godina) {
    return (godina % 4 == 0 && godina % 100 != 0) || (godina % 400 == 0);
}

static int ucitajDatumKorisnicki(Datum *out) {
    char buf[64];
    printf("Unesite datum (DD.MM.GGGG): ");
    if (!ucitajRed(buf, sizeof(buf))) {
        return 0;
    }
    int d = 0, m = 0, g = 0;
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

    if (!parsirajInt(buf, &d) || !parsirajInt(p1 + 1, &m) || !parsirajInt(p2 + 1, &g)) {
        return 0;
    }

    Datum kandidat;
    kandidat.dan = d;
    kandidat.mjesec = m;
    kandidat.godina = g;
    if (!validanDatum(kandidat)) {
        return 0;
    }
    *out = kandidat;
    return 1;
}

static int potvrdiAkciju(const char *pitanje) {
    char buf[32];
    while (1) {
        printf("%s (d/n, o za odustajanje): ", pitanje);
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
        printf("Neispravan unos. Unesite d, n ili o.\n");
    }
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

static void ispisiKanalRed(const Kanal *k) {
    if (!k) {
        return;
    }
    printf("ID: %d | Šifra: %d | Naziv: %s | Medij: %s | Publika: %s | "
           "CPC: %ld feninga (%.2f KM) | Od: %02d.%02d.%04d | %s\n",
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

static int imaPovezaneOglase(const Podaci *podaci, int sifraKanala) {
    if (!podaci) {
        return 0;
    }
    for (size_t i = 0; i < podaci->oglasi.broj; ++i) {
        if (podaci->oglasi.niz[i].sifraKanala == sifraKanala) {
            return 1;
        }
    }
    return 0;
}

static int imaPovezaneUcinke(const Podaci *podaci, int sifraKanala) {
    if (!podaci) {
        return 0;
    }
    for (size_t i = 0; i < podaci->ucinci.broj; ++i) {
        int oglasId = podaci->ucinci.niz[i].oglasId;
        for (size_t j = 0; j < podaci->oglasi.broj; ++j) {
            if (podaci->oglasi.niz[j].id == oglasId &&
                podaci->oglasi.niz[j].sifraKanala == sifraKanala) {
                return 1;
            }
        }
    }
    return 0;
}

static int brojZapisaHistorije(const ListaKanala *lista, int sifraKanala) {
    int brojac = 0;
    if (!lista) {
        return 0;
    }
    for (size_t i = 0; i < lista->broj; ++i) {
        if (lista->niz[i].sifraKanala == sifraKanala) {
            ++brojac;
        }
    }
    return brojac;
}

static int gGlobalniSortSmjer = 1;

static int porediKanalPoCijeniQsort(const void *a, const void *b) {
    const Kanal *ka = (const Kanal *)a;
    const Kanal *kb = (const Kanal *)b;

    if (ka->cijenaKlika < kb->cijenaKlika) {
        return -1 * gGlobalniSortSmjer;
    }
    if (ka->cijenaKlika > kb->cijenaKlika) {
        return 1 * gGlobalniSortSmjer;
    }
    int cmpDatum = uporediDatum(ka->datumPrimjene, kb->datumPrimjene);
    if (cmpDatum != 0) {
        return cmpDatum;
    }
    return strcmp(ka->naziv, kb->naziv);
}

/* -------------------- Memorija i identifikatori -------------------- */

void oslobodiKanale(ListaKanala *lista) {
    if (!lista) {
        return;
    }
    free(lista->niz);
    lista->niz = NULL;
    lista->broj = 0;
    lista->kapacitet = 0;
}

int osigurajKapacitetKanala(ListaKanala *lista, size_t trazeniKapacitet) {
    if (!lista) {
        return 0;
    }
    if (trazeniKapacitet <= lista->kapacitet) {
        return 1;
    }

    size_t noviKap = lista->kapacitet == 0 ? 8 : lista->kapacitet;
    while (noviKap < trazeniKapacitet) {
        if (noviKap > SIZE_MAX / 2) {
            noviKap = trazeniKapacitet;
            break;
        }
        noviKap *= 2;
    }

    if (noviKap > SIZE_MAX / sizeof(Kanal)) {
        return 0;
    }

    Kanal *noviNiz = (Kanal *)realloc(lista->niz, noviKap * sizeof(Kanal));
    if (!noviNiz) {
        return 0;
    }

    lista->niz = noviNiz;
    lista->kapacitet = noviKap;
    return 1;
}

Kanal *nadjiKanalPoId(ListaKanala *lista, int id) {
    if (!lista) {
        return NULL;
    }
    for (size_t i = 0; i < lista->broj; ++i) {
        if (lista->niz[i].id == id) {
            return &lista->niz[i];
        }
    }
    return NULL;
}

int sljedeciIdKanala(const ListaKanala *lista) {
    int maxId = 0;
    if (!lista) {
        return 1;
    }
    for (size_t i = 0; i < lista->broj; ++i) {
        if (lista->niz[i].id > maxId) {
            maxId = lista->niz[i].id;
        }
    }
    return maxId + 1;
}

int sljedecaSifraKanala(const ListaKanala *lista) {
    int maxSifra = 0;
    if (!lista) {
        return 1;
    }
    for (size_t i = 0; i < lista->broj; ++i) {
        if (lista->niz[i].sifraKanala > maxSifra) {
            maxSifra = lista->niz[i].sifraKanala;
        }
    }
    return maxSifra + 1;
}

/* -------------------- Validacije i datumi -------------------- */

int validanDatum(Datum d) {
    if (d.godina < 1900 || d.godina > 2100) {
        return 0;
    }
    if (d.mjesec < 1 || d.mjesec > 12) {
        return 0;
    }
    static const int dani[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    int maxDan = dani[d.mjesec - 1];
    if (d.mjesec == 2 && jePrestupna(d.godina)) {
        maxDan = 29;
    }
    return d.dan >= 1 && d.dan <= maxDan;
}

int uporediDatum(Datum a, Datum b) {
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

int postojiCijenaNaDatum(const ListaKanala *lista, int sifraKanala, Datum datum, int izuzmiId) {
    if (!lista) {
        return 0;
    }
    for (size_t i = 0; i < lista->broj; ++i) {
        const Kanal *k = &lista->niz[i];
        if (k->id == izuzmiId) {
            continue;
        }
        if (k->sifraKanala == sifraKanala && uporediDatum(k->datumPrimjene, datum) == 0) {
            return 1;
        }
    }
    return 0;
}

/* -------------------- Historija cijena i pretraga -------------------- */

Kanal *nadjiCijenu(ListaKanala *lista, int sifraKanala, Datum datum) {
    if (!lista || !validanDatum(datum)) {
        return NULL;
    }

    Kanal *najbolji = NULL;
    for (size_t i = 0; i < lista->broj; ++i) {
        Kanal *k = &lista->niz[i];
        if (k->sifraKanala != sifraKanala) {
            continue;
        }
        if (uporediDatum(k->datumPrimjene, datum) <= 0) {
            if (!najbolji || uporediDatum(k->datumPrimjene, najbolji->datumPrimjene) > 0) {
                najbolji = k;
            }
        }
    }
    return najbolji;
}

/* -------------------- CRUD i poslovna pravila -------------------- */

int dodajKanal(Podaci *podaci, const Kanal *noviKanal) {
    if (!podaci || !noviKanal) {
        return 0;
    }
    if (noviKanal->cijenaKlika <= 0 || !validanDatum(noviKanal->datumPrimjene)) {
        return 0;
    }
    if (noviKanal->naziv[0] == '\0' || sadrziTab(noviKanal->naziv) || sadrziTab(noviKanal->ciljnaPublika)) {
        return 0;
    }

    int sifra = noviKanal->sifraKanala > 0 ? noviKanal->sifraKanala : sljedecaSifraKanala(&podaci->kanali);
    if (postojiCijenaNaDatum(&podaci->kanali, sifra, noviKanal->datumPrimjene, -1)) {
        return 0;
    }

    if (!osigurajKapacitetKanala(&podaci->kanali, podaci->kanali.broj + 1)) {
        return 0;
    }

    Kanal zapis = *noviKanal;
    zapis.id = sljedeciIdKanala(&podaci->kanali);
    zapis.sifraKanala = sifra;
    zapis.dostupan = (noviKanal->dostupan != 0) ? 1 : 0;

    podaci->kanali.niz[podaci->kanali.broj++] = zapis;
    podaci->imaIzmjena = 1;
    return 1;
}

int dodajNovuCijenu(Podaci *podaci, int sifraKanala, Datum datumPrimjene, long cijenaKlika) {
    if (!podaci || cijenaKlika <= 0 || !validanDatum(datumPrimjene)) {
        return 0;
    }
    if (postojiCijenaNaDatum(&podaci->kanali, sifraKanala, datumPrimjene, -1)) {
        return 0;
    }

    const Kanal *referentni = NULL;
    for (size_t i = 0; i < podaci->kanali.broj; ++i) {
        if (podaci->kanali.niz[i].sifraKanala == sifraKanala) {
            referentni = &podaci->kanali.niz[i];
            break;
        }
    }
    if (!referentni) {
        return 0;
    }

    Kanal novi = *referentni;
    novi.datumPrimjene = datumPrimjene;
    novi.cijenaKlika = cijenaKlika;
    return dodajKanal(podaci, &novi);
}

int izmijeniKanal(Podaci *podaci, int id, const Kanal *azuriran) {
    if (!podaci || !azuriran) {
        return 0;
    }
    Kanal *k = nadjiKanalPoId(&podaci->kanali, id);
    if (!k) {
        return 0;
    }
    if (azuriran->cijenaKlika <= 0 || !validanDatum(azuriran->datumPrimjene)) {
        return 0;
    }
    if (azuriran->naziv[0] == '\0' || sadrziTab(azuriran->naziv) || sadrziTab(azuriran->ciljnaPublika)) {
        return 0;
    }
    if (postojiCijenaNaDatum(&podaci->kanali, k->sifraKanala, azuriran->datumPrimjene, k->id)) {
        return 0;
    }

    strncpy(k->naziv, azuriran->naziv, DUZINA_TEKSTA - 1);
    k->naziv[DUZINA_TEKSTA - 1] = '\0';

    strncpy(k->vrstaMedija, azuriran->vrstaMedija, DUZINA_TEKSTA - 1);
    k->vrstaMedija[DUZINA_TEKSTA - 1] = '\0';

    strncpy(k->ciljnaPublika, azuriran->ciljnaPublika, DUZINA_TEKSTA - 1);
    k->ciljnaPublika[DUZINA_TEKSTA - 1] = '\0';

    k->cijenaKlika = azuriran->cijenaKlika;
    k->datumPrimjene = azuriran->datumPrimjene;
    k->dostupan = (azuriran->dostupan != 0) ? 1 : 0;

    podaci->imaIzmjena = 1;
    return 1;
}

int promijeniDostupnostKanala(Podaci *podaci, int id, int dostupan) {
    if (!podaci) {
        return 0;
    }
    Kanal *k = nadjiKanalPoId(&podaci->kanali, id);
    if (!k) {
        return 0;
    }
    int novaVrijednost = (dostupan != 0) ? 1 : 0;
    for (size_t i = 0; i < podaci->kanali.broj; ++i) {
        if (podaci->kanali.niz[i].sifraKanala == k->sifraKanala) {
            podaci->kanali.niz[i].dostupan = novaVrijednost;
        }
    }
    podaci->imaIzmjena = 1;
    return 1;
}

int obrisiKanal(Podaci *podaci, int id, int imaPovezanihOglasaParam, int imaObracunaParam) {
    if (!podaci) {
        return 0;
    }

    size_t idx = podaci->kanali.broj;
    for (size_t i = 0; i < podaci->kanali.broj; ++i) {
        if (podaci->kanali.niz[i].id == id) {
            idx = i;
            break;
        }
    }
    if (idx == podaci->kanali.broj) {
        return 0;
    }

    int sifra = podaci->kanali.niz[idx].sifraKanala;
    int oglasiBlok = imaPovezanihOglasaParam || imaPovezaneOglase(podaci, sifra);
    int obracuniBlok = imaObracunaParam || imaPovezaneUcinke(podaci, sifra);
    int brojHistorije = brojZapisaHistorije(&podaci->kanali, sifra);

    if (oglasiBlok || obracuniBlok || brojHistorije > 1) {
        return 0;
    }

    for (size_t i = idx; i + 1 < podaci->kanali.broj; ++i) {
        podaci->kanali.niz[i] = podaci->kanali.niz[i + 1];
    }
    podaci->kanali.broj--;
    podaci->imaIzmjena = 1;
    return 1;
}

/* -------------------- Kalkulator, filtriranje, sortiranje i izvoz -------------------- */

void izracunajKlikoveZaBudzet(long budzetFeninga, long cijenaKlikaFeninga,
                                long *brojKlikova, long *ostatakFeninga) {
    if (!brojKlikova || !ostatakFeninga) {
        return;
    }
    if (budzetFeninga < 0 || cijenaKlikaFeninga <= 0) {
        *brojKlikova = 0;
        *ostatakFeninga = budzetFeninga > 0 ? budzetFeninga : 0;
        return;
    }
    *brojKlikova = budzetFeninga / cijenaKlikaFeninga;
    *ostatakFeninga = budzetFeninga % cijenaKlikaFeninga;
}

size_t filtrirajKanale(const ListaKanala *lista, const char *ciljnaPublika,
                       int samoDostupni, Kanal **izlazniNiz) {
    if (!lista || !izlazniNiz) {
        return 0;
    }
    *izlazniNiz = NULL;

    size_t kapacitet = lista->broj > 0 ? lista->broj : 1;
    Kanal *rezultat = (Kanal *)malloc(kapacitet * sizeof(Kanal));
    if (!rezultat) {
        return 0;
    }

    size_t broj = 0;
    for (size_t i = 0; i < lista->broj; ++i) {
        const Kanal *k = &lista->niz[i];
        if (samoDostupni && !k->dostupan) {
            continue;
        }
        if (!sadrziPodstringBezRazlike(k->ciljnaPublika, ciljnaPublika)) {
            continue;
        }
        rezultat[broj++] = *k;
    }

    *izlazniNiz = rezultat;
    return broj;
}

void sortirajKanalePoCijeni(Kanal *niz, size_t broj, int uzlazno) {
    if (!niz || broj < 2) {
        return;
    }
    gGlobalniSortSmjer = uzlazno ? 1 : -1;
    qsort(niz, broj, sizeof(Kanal), porediKanalPoCijeniQsort);
}

int izveziFiltriraneKanale(const ListaKanala *lista, const char *izlaznaPutanja,
                           const char *ciljnaPublika, int samoDostupni, int sortirajPoCijeni) {
    if (!lista || !izlaznaPutanja || izlaznaPutanja[0] == '\0') {
        return 0;
    }

    Kanal *filtrirani = NULL;
    size_t broj = filtrirajKanale(lista, ciljnaPublika, samoDostupni, &filtrirani);
    if (!filtrirani && broj > 0) {
        return 0;
    }

    if (sortirajPoCijeni && broj > 1) {
        sortirajKanalePoCijeni(filtrirani, broj, 1);
    }

    char privremena[260];
    snprintf(privremena, sizeof(privremena), "%s.tmp", izlaznaPutanja);

    FILE *f = fopen(privremena, "w");
    if (!f) {
        free(filtrirani);
        return 0;
    }

    fprintf(f, "id\tsifraKanala\tnaziv\tvrstaMedija\tciljnaPublika\t"
               "cijenaKlika\tdan\tmjesec\tgodina\tdostupan\n");
    for (size_t i = 0; i < broj; ++i) {
        const Kanal *k = &filtrirani[i];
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
    free(filtrirani);
    if (greska) {
        remove(privremena);
        return 0;
    }

    remove(izlaznaPutanja);
    if (rename(privremena, izlaznaPutanja) != 0) {
        return 0;
    }
    return 1;
}

/* -------------------- Učitavanje i čuvanje datoteke -------------------- */

int ucitajKanale(ListaKanala *lista, const char *putanja) {
    if (!lista || !putanja) {
        return 0;
    }

    FILE *f = fopen(putanja, "r");
    if (!f) {
        return 0;
    }

    char red[1024];
    size_t brojReda = 0;

    if (fgets(red, sizeof(red), f)) {
        brojReda++; /* Preskačemo zaglavlje */
    }

    while (fgets(red, sizeof(red), f)) {
        brojReda++;
        ukloniNoviRed(red);
        if (red[0] == '\0') {
            continue;
        }

        char *polja[10];
        polja[0] = red;
        int kolona = 0;
        for (char *p = red; *p != '\0' && kolona < 9; ++p) {
            if (*p == '\t') {
                *p = '\0';
                polja[++kolona] = p + 1;
            }
        }

        if (kolona != 9) {
            fprintf(stderr, "Upozorenje: oštećen red %zu u datoteci %s.\n", brojReda, putanja);
            continue;
        }

        Kanal k;
        memset(&k, 0, sizeof(k));
        if (!parsirajInt(polja[0], &k.id) ||
            !parsirajInt(polja[1], &k.sifraKanala) ||
            !parsirajLong(polja[5], &k.cijenaKlika) ||
            !parsirajInt(polja[6], &k.datumPrimjene.dan) ||
            !parsirajInt(polja[7], &k.datumPrimjene.mjesec) ||
            !parsirajInt(polja[8], &k.datumPrimjene.godina) ||
            !parsirajInt(polja[9], &k.dostupan)) {
            fprintf(stderr, "Upozorenje: neispravan format u redu %zu (%s).\n", brojReda, putanja);
            continue;
        }

        if (k.cijenaKlika <= 0 || !validanDatum(k.datumPrimjene)) {
            fprintf(stderr, "Upozorenje: nevažeća cijena ili datum u redu %zu (%s).\n", brojReda, putanja);
            continue;
        }

        if (nadjiKanalPoId(lista, k.id) != NULL) {
            fprintf(stderr, "Upozorenje: dupli ID %d u redu %zu (%s).\n", k.id, brojReda, putanja);
            continue;
        }

        strncpy(k.naziv, polja[2], DUZINA_TEKSTA - 1);
        strncpy(k.vrstaMedija, polja[3], DUZINA_TEKSTA - 1);
        strncpy(k.ciljnaPublika, polja[4], DUZINA_TEKSTA - 1);
        k.dostupan = (k.dostupan != 0) ? 1 : 0;

        if (!osigurajKapacitetKanala(lista, lista->broj + 1)) {
            fprintf(stderr, "Greška: nema dovoljno memorije pri učitavanju.\n");
            fclose(f);
            return 0;
        }
        lista->niz[lista->broj++] = k;
    }

    fclose(f);
    return 1;
}

int sacuvajKanale(ListaKanala *lista, const char *putanja) {
    if (!lista || !putanja || putanja[0] == '\0') {
        return 0;
    }

    char privremena[260];
    snprintf(privremena, sizeof(privremena), "%s.tmp", putanja);

    FILE *f = fopen(privremena, "w");
    if (!f) {
        return 0;
    }

    fprintf(f, "id\tsifraKanala\tnaziv\tvrstaMedija\tciljnaPublika\t"
               "cijenaKlika\tdan\tmjesec\tgodina\tdostupan\n");
    for (size_t i = 0; i < lista->broj; ++i) {
        const Kanal *k = &lista->niz[i];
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

    if (ferror(f) || fclose(f) != 0) {
        remove(privremena);
        return 0;
    }

    remove(putanja);
    if (rename(privremena, putanja) != 0) {
        return 0;
    }
    return 1;
}

/* -------------------- Korisnički podmeni -------------------- */

static void akcijaDodajKanal(Podaci *podaci) {
    char buf[DUZINA_TEKSTA];
    Kanal nov;
    memset(&nov, 0, sizeof(nov));

    printf("\n--- Dodavanje novog kanala (prazan unos ili 'o' prekid) ---\n");
    printf("Naziv kanala: ");
    if (!ucitajRed(buf, sizeof(buf)) || buf[0] == '\0' || strcmp(buf, "o") == 0 || sadrziTab(buf)) {
        printf("Odustato ili neispravan naziv.\n");
        return;
    }
    strncpy(nov.naziv, buf, DUZINA_TEKSTA - 1);

    printf("Vrsta medija: ");
    if (!ucitajRed(buf, sizeof(buf)) || buf[0] == '\0' || sadrziTab(buf)) {
        printf("Neispravna vrsta medija.\n");
        return;
    }
    strncpy(nov.vrstaMedija, buf, DUZINA_TEKSTA - 1);

    printf("Ciljna publika: ");
    if (!ucitajRed(buf, sizeof(buf)) || buf[0] == '\0' || sadrziTab(buf)) {
        printf("Neispravna ciljna publika.\n");
        return;
    }
    strncpy(nov.ciljnaPublika, buf, DUZINA_TEKSTA - 1);

    printf("Cijena jednog klika u feningima (npr. 40 za 0,40 KM): ");
    if (!ucitajRed(buf, sizeof(buf)) || !parsirajLong(buf, &nov.cijenaKlika) || nov.cijenaKlika <= 0) {
        printf("Cijena mora biti pozitivan cijeli broj u feningima.\n");
        return;
    }

    if (!ucitajDatumKorisnicki(&nov.datumPrimjene)) {
        printf("Neispravan datum.\n");
        return;
    }

    nov.sifraKanala = sljedecaSifraKanala(&podaci->kanali);
    nov.dostupan = 1;

    if (!dodajKanal(podaci, &nov)) {
        printf("Nije moguće dodati kanal (provjerite duplikat datuma ili memoriju).\n");
        return;
    }
    printf("Kanal je uspješno dodan.\n");
}

static void akcijaDodajNovuCijenu(Podaci *podaci) {
    char buf[64];
    int sifra = 0;
    printf("Šifra kanala: ");
    if (!ucitajRed(buf, sizeof(buf)) || !parsirajInt(buf, &sifra)) {
        printf("Neispravna šifra.\n");
        return;
    }

    Datum datum;
    if (!ucitajDatumKorisnicki(&datum)) {
        printf("Neispravan datum.\n");
        return;
    }

    long novaCijena = 0;
    printf("Nova cijena klika u feningima: ");
    if (!ucitajRed(buf, sizeof(buf)) || !parsirajLong(buf, &novaCijena) || novaCijena <= 0) {
        printf("Cijena mora biti pozitivna.\n");
        return;
    }

    const Kanal *trenutna = nadjiCijenu(&podaci->kanali, sifra, datum);
    if (trenutna) {
        printf("Prethodna važeća cijena: %.2f KM -> Nova cijena: %.2f KM\n",
               (double)trenutna->cijenaKlika / 100.0, (double)novaCijena / 100.0);
    }

    if (!potvrdiAkciju("Sačuvati novu cijenu u historiji")) {
        printf("Odustato.\n");
        return;
    }

    if (!dodajNovuCijenu(podaci, sifra, datum, novaCijena)) {
        printf("Odbijeno: kanal ne postoji ili već postoji cijena na taj datum.\n");
        return;
    }
    printf("Nova cijena je sačuvana; raniji oglasi zadržavaju svoje cijene.\n");
}

static void akcijaIzmijeniKanal(Podaci *podaci) {
    char buf[DUZINA_TEKSTA];
    int id = 0;
    printf("ID zapisa kanala za izmjenu: ");
    if (!ucitajRed(buf, sizeof(buf)) || !parsirajInt(buf, &id)) {
        printf("Neispravan ID.\n");
        return;
    }

    Kanal *stari = nadjiKanalPoId(&podaci->kanali, id);
    if (!stari) {
        printf("Zapis nije pronađen.\n");
        return;
    }

    Kanal novi = *stari;
    printf("Novi naziv (trenutno: %s): ", stari->naziv);
    if (!ucitajRed(buf, sizeof(buf)) || buf[0] == '\0' || sadrziTab(buf)) {
        printf("Neispravan unos.\n");
        return;
    }
    strncpy(novi.naziv, buf, DUZINA_TEKSTA - 1);

    printf("Nova ciljna publika (trenutno: %s): ", stari->ciljnaPublika);
    if (!ucitajRed(buf, sizeof(buf)) || buf[0] == '\0' || sadrziTab(buf)) {
        printf("Neispravan unos.\n");
        return;
    }
    strncpy(novi.ciljnaPublika, buf, DUZINA_TEKSTA - 1);

    printf("Nova cijena u feningima (trenutno: %ld): ", stari->cijenaKlika);
    if (!ucitajRed(buf, sizeof(buf)) || !parsirajLong(buf, &novi.cijenaKlika) || novi.cijenaKlika <= 0) {
        printf("Neispravna cijena.\n");
        return;
    }

    printf("Staro: %s | %s | %ld fen. -> Novo: %s | %s | %ld fen.\n",
           stari->naziv, stari->ciljnaPublika, stari->cijenaKlika,
           novi.naziv, novi.ciljnaPublika, novi.cijenaKlika);

    if (!potvrdiAkciju("Potvrditi izmjenu")) {
        printf("Odustato.\n");
        return;
    }

    if (!izmijeniKanal(podaci, id, &novi)) {
        printf("Izmjena odbijena.\n");
        return;
    }
    printf("Kanal je izmijenjen.\n");
}

static void akcijaPromijeniDostupnost(Podaci *podaci) {
    char buf[64];
    int id = 0;
    printf("ID kanala: ");
    if (!ucitajRed(buf, sizeof(buf)) || !parsirajInt(buf, &id)) {
        printf("Neispravan ID.\n");
        return;
    }

    Kanal *k = nadjiKanalPoId(&podaci->kanali, id);
    if (!k) {
        printf("Kanal nije pronađen.\n");
        return;
    }

    int nova = k->dostupan ? 0 : 1;
    printf("Promjena dostupnosti za šifru %d: %s -> %s\n",
           k->sifraKanala,
           k->dostupan ? "Dostupan" : "Povucen",
           nova ? "Dostupan" : "Povucen");

    if (!potvrdiAkciju("Potvrditi promjenu dostupnosti")) {
        printf("Odustato.\n");
        return;
    }

    if (promijeniDostupnostKanala(podaci, id, nova)) {
        printf("Dostupnost je ažurirana (raniji obračuni ostaju sačuvani).\n");
    }
}

static void akcijaObrisiKanal(Podaci *podaci) {
    char buf[64];
    int id = 0;
    printf("ID zapisa za brisanje: ");
    if (!ucitajRed(buf, sizeof(buf)) || !parsirajInt(buf, &id)) {
        printf("Neispravan ID.\n");
        return;
    }

    Kanal *k = nadjiKanalPoId(&podaci->kanali, id);
    if (!k) {
        printf("Zapis nije pronađen.\n");
        return;
    }

    int sifra = k->sifraKanala;
    int oglasi = imaPovezaneOglase(podaci, sifra);
    int ucinci = imaPovezaneUcinke(podaci, sifra);
    int historija = brojZapisaHistorije(&podaci->kanali, sifra);

    if (oglasi || ucinci || historija > 1) {
        printf("Brisanje nije dozvoljeno: ");
        if (oglasi) printf("postoje povezani oglasi; ");
        if (ucinci) printf("postoje obračuni učinka; ");
        if (historija > 1) printf("kanal ima više zapisa u historiji cijena (%d); ", historija);
        printf("možete ga povući iz ponude.\n");
        return;
    }

    if (!potvrdiAkciju("Potvrditi brisanje nepovezanog zapisa")) {
        printf("Odustato.\n");
        return;
    }

    if (obrisiKanal(podaci, id, 0, 0)) {
        printf("Zapis je obrisan.\n");
    }
}

static void akcijaFiltrirajISortiraj(const ListaKanala *lista) {
    char publika[DUZINA_TEKSTA];
    printf("Ciljna publika (prazno za sve): ");
    if (!ucitajRed(publika, sizeof(publika))) {
        return;
    }

    Kanal *niz = NULL;
    size_t broj = filtrirajKanale(lista, publika, 1, &niz);
    sortirajKanalePoCijeni(niz, broj, 1);

    printf("\n--- Dostupni kanali (od najjeftinijeg) ---\n");
    for (size_t i = 0; i < broj; ++i) {
        ispisiKanalRed(&niz[i]);
    }
    free(niz);
}

static void akcijaKalkulatorKlikova(ListaKanala *lista) {
    char buf[64];
    int sifra = 0;
    printf("Šifra kanala: ");
    if (!ucitajRed(buf, sizeof(buf)) || !parsirajInt(buf, &sifra)) {
        printf("Neispravna šifra.\n");
        return;
    }

    Datum datum;
    if (!ucitajDatumKorisnicki(&datum)) {
        printf("Neispravan datum.\n");
        return;
    }

    long budzet = 0;
    printf("Budžet u feningima (npr. 100000 za 1000 KM): ");
    if (!ucitajRed(buf, sizeof(buf)) || !parsirajLong(buf, &budzet) || budzet < 0) {
        printf("Neispravan budžet.\n");
        return;
    }

    Kanal *k = nadjiCijenu(lista, sifra, datum);
    if (!k) {
        printf("Nema važeće cijene za odabrani kanal i datum.\n");
        return;
    }

    long klikovi = 0, ostatak = 0;
    izracunajKlikoveZaBudzet(budzet, k->cijenaKlika, &klikovi, &ostatak);
    printf("Važeća cijena: %.2f KM | Moguće klikova: %ld | Ostatak: %.2f KM\n",
           (double)k->cijenaKlika / 100.0, klikovi, (double)ostatak / 100.0);
}

void meniKanali(Podaci *podaci) {
    if (!podaci) {
        return;
    }

    char buf[64];
    int izbor = -1;

    while (izbor != 0) {
        printf("\n=== KANALI I CJENOVNICI ===\n");
        printf("1. Dodaj kanal\n");
        printf("2. Pregled svih zapisa (uključujući historiju cijena)\n");
        printf("3. Pretraga po ID-u\n");
        printf("4. Izmijeni kanal\n");
        printf("5. Obriši nepovezan zapis\n");
        printf("6. Dodaj novu cijenu u historiju\n");
        printf("7. Promijeni dostupnost (povuci/vrati)\n");
        printf("8. Filtriraj po ciljnoj publici (sortirano po cijeni)\n");
        printf("9. Kalkulator klikova za budžet i datum\n");
        printf("0. Nazad na glavni meni\n");
        printf("Izbor: ");

        if (!ucitajRed(buf, sizeof(buf)) || !parsirajInt(buf, &izbor)) {
            printf("Neispravan izbor.\n");
            izbor = -1;
            continue;
        }

        switch (izbor) {
            case 1: akcijaDodajKanal(podaci); break;
            case 2:
                for (size_t i = 0; i < podaci->kanali.broj; ++i) {
                    ispisiKanalRed(&podaci->kanali.niz[i]);
                }
                break;
            case 3: {
                int id = 0;
                printf("Unesite ID: ");
                if (ucitajRed(buf, sizeof(buf)) && parsirajInt(buf, &id)) {
                    Kanal *k = nadjiKanalPoId(&podaci->kanali, id);
                    if (k) ispisiKanalRed(k);
                    else printf("Zapis nije pronađen.\n");
                }
                break;
            }
            case 4: akcijaIzmijeniKanal(podaci); break;
            case 5: akcijaObrisiKanal(podaci); break;
            case 6: akcijaDodajNovuCijenu(podaci); break;
            case 7: akcijaPromijeniDostupnost(podaci); break;
            case 8: akcijaFiltrirajISortiraj(&podaci->kanali); break;
            case 9: akcijaKalkulatorKlikova(&podaci->kanali); break;
            case 0: break;
            default: printf("Nepostojeća opcija.\n"); break;
        }
    }
}
