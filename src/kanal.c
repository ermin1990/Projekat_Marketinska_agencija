/* PRIVREMENO: učitavanje i spasavanje kanala je zaduženje Sulja Ćatića
 * (zadatak #7), ali bez ovoga program ne može da se poveže. Ermin je
 * napisao radnu verziju po šablonu kampanje; Suljo je može preuzeti ili
 * zamijeniti svojom. */

#include "kanal.h"
#include "unos.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

void meniKanali(Podaci *podaci)
{
    (void)podaci;
    printf("\nKanali i cjenovnici: ovaj dio je još u izradi.\n");
}

/* ===================== DATOTEKA ===================== */

#define DUZINA_REDA 256
#define NAJVECI_ID 1000000
#define NAJVECI_IZNOS 99999999999L

static const char *ZAGLAVLJE =
    "id\tsifraKanala\tnaziv\tvrstaMedija\tciljnaPublika\t"
    "cijenaKlika\tdatumDan\tdatumMjesec\tdatumGodina\tdostupan";

static void ukloniNoviRed(char *red)
{
    red[strcspn(red, "\n")] = '\0';
}

static int razdvojiRed(char *red, char *polja[], int najvise)
{
    int broj = 0;
    char *pocetak = red;
    char *kraj;

    while (*pocetak == '\t') {
        pocetak++;
    }
    kraj = pocetak;

    for (;;) {
        if (*kraj == '\t' || *kraj == '\0') {
            if (broj >= najvise) {
                return najvise + 1;
            }
            polja[broj] = pocetak;
            broj++;
            if (*kraj == '\0') {
                return broj;
            }
            *kraj = '\0';
            pocetak = kraj + 1;
        }
        kraj++;
    }
}

static int procitajBroj(const char *tekst, long najmanji, long najveci, long *broj)
{
    char *kraj;
    long vrijednost;

    errno = 0;
    vrijednost = strtol(tekst, &kraj, 10);
    if (kraj == tekst || *kraj != '\0' || errno != 0 ||
        vrijednost < najmanji || vrijednost > najveci) {
        return 0;
    }
    *broj = vrijednost;
    return 1;
}

static int kopirajTekst(const char *izvor, char *odrediste)
{
    if (izvor[0] == '\0' || strlen(izvor) >= DUZINA_TEKSTA) {
        return 0;
    }
    strcpy(odrediste, izvor);
    return 1;
}

static int dodajUNiz(ListaKanala *lista, Kanal zapis)
{
    Kanal *noviNiz;
    size_t noviKapacitet;

    if (lista->broj == lista->kapacitet) {
        noviKapacitet = lista->kapacitet == 0 ? 8 : lista->kapacitet * 2;
        noviNiz = realloc(lista->niz, noviKapacitet * sizeof(Kanal));
        if (noviNiz == NULL) {
            return 0;
        }
        lista->niz = noviNiz;
        lista->kapacitet = noviKapacitet;
    }
    lista->niz[lista->broj] = zapis;
    lista->broj++;
    return 1;
}

/* Pretvara jedan red datoteke u kanal. Vraća NULL ako je red ispravan. */
static const char *pretvoriRed(char *red, Kanal *k)
{
    char *polja[10];
    long broj;

    if (razdvojiRed(red, polja, 10) != 10) {
        return "pogrešan broj polja";
    }

    if (!procitajBroj(polja[0], 1, NAJVECI_ID, &broj)) {
        return "pogrešan id";
    }
    k->id = (int)broj;

    if (!procitajBroj(polja[1], 1, NAJVECI_ID, &broj)) {
        return "pogrešna šifra kanala";
    }
    k->sifraKanala = (int)broj;

    if (!kopirajTekst(polja[2], k->naziv)) {
        return "naziv je prazan ili predug";
    }
    if (!kopirajTekst(polja[3], k->vrstaMedija)) {
        return "vrsta medija je prazna ili preduga";
    }
    if (!kopirajTekst(polja[4], k->ciljnaPublika)) {
        return "ciljna publika je prazna ili preduga";
    }

    if (!procitajBroj(polja[5], 1, NAJVECI_IZNOS, &broj)) {
        return "cijena klika nije pozitivna";
    }
    k->cijenaKlika = broj;

    if (!procitajBroj(polja[6], 1, 31, &broj)) {
        return "pogrešan dan primjene";
    }
    k->datumPrimjene.dan = (int)broj;
    if (!procitajBroj(polja[7], 1, 12, &broj)) {
        return "pogrešan mjesec primjene";
    }
    k->datumPrimjene.mjesec = (int)broj;
    if (!procitajBroj(polja[8], 1900, 2100, &broj)) {
        return "pogrešna godina primjene";
    }
    k->datumPrimjene.godina = (int)broj;
    if (!datumPostoji(k->datumPrimjene)) {
        return "datum primjene ne postoji";
    }

    if (!procitajBroj(polja[9], 0, 1, &broj)) {
        return "pogrešna oznaka dostupnosti";
    }
    k->dostupan = (int)broj;

    return NULL;
}

static int nadjiId(ListaKanala *lista, int id)
{
    for (size_t i = 0; i < lista->broj; i++) {
        if (lista->niz[i].id == id) {
            return 1;
        }
    }
    return 0;
}

static int ucitajRedove(FILE *datoteka, ListaKanala *lista)
{
    char red[DUZINA_REDA];
    int brojReda = 1;
    int brojGresaka = 0;

    while (fgets(red, sizeof(red), datoteka) != NULL) {
        Kanal k = {0};
        const char *greska = NULL;

        brojReda++;
        ukloniNoviRed(red);
        if (red[0] == '\0') {
            continue;
        }

        greska = pretvoriRed(red, &k);
        if (greska == NULL && nadjiId(lista, k.id)) {
            greska = "id se ponavlja";
        }
        if (greska == NULL && !dodajUNiz(lista, k)) {
            greska = "nema dovoljno memorije";
        }
        if (greska != NULL) {
            printf("Greska u redu %d: %s.\n", brojReda, greska);
            brojGresaka++;
        }
    }
    return brojGresaka;
}

int ucitajKanale(ListaKanala *lista, const char *putanja)
{
    FILE *datoteka = fopen(putanja, "r");
    char red[DUZINA_REDA];
    int brojGresaka;

    lista->niz = NULL;
    lista->broj = 0;
    lista->kapacitet = 0;

    if (datoteka == NULL) {
        printf("Datoteka %s ne postoji, kreiram praznu.\n", putanja);
        return sacuvajKanale(lista, putanja);
    }
    if (fgets(red, sizeof(red), datoteka) == NULL) {
        fclose(datoteka);
        return 1;
    }
    ukloniNoviRed(red);
    if (strcmp(red, ZAGLAVLJE) != 0) {
        printf("Greska u redu 1: zaglavlje datoteke nije ispravno.\n");
        fclose(datoteka);
        return 0;
    }

    brojGresaka = ucitajRedove(datoteka, lista);
    fclose(datoteka);
    if (brojGresaka > 0) {
        printf("Datoteka %s ima gresaka (%d). Nista nije ucitano.\n",
               putanja, brojGresaka);
        lista->broj = 0;
        return 0;
    }
    return 1;
}

int sacuvajKanale(ListaKanala *lista, const char *putanja)
{
    char privremena[256];
    FILE *datoteka;
    int uspjelo = 1;

    if (strlen(putanja) > 200) {
        printf("Putanja je predugacka.\n");
        return 0;
    }
    strcpy(privremena, putanja);
    strcat(privremena, ".tmp");

    datoteka = fopen(privremena, "w");
    if (datoteka == NULL) {
        printf("Greska: ne mogu napraviti %s. Postoji li mapa podaci?\n",
               privremena);
        return 0;
    }

    if (fprintf(datoteka, "%s\n", ZAGLAVLJE) < 0) {
        uspjelo = 0;
    }
    for (size_t i = 0; i < lista->broj; i++) {
        Kanal *k = &lista->niz[i];
        if (fprintf(datoteka,
                    "%d\t%d\t%s\t%s\t%s\t%ld\t%d\t%d\t%d\t%d\n",
                    k->id, k->sifraKanala, k->naziv, k->vrstaMedija,
                    k->ciljnaPublika, k->cijenaKlika,
                    k->datumPrimjene.dan, k->datumPrimjene.mjesec,
                    k->datumPrimjene.godina, k->dostupan) < 0) {
            uspjelo = 0;
        }
    }
    if (fclose(datoteka) != 0) {
        uspjelo = 0;
    }
    if (uspjelo && rename(privremena, putanja) != 0) {
        uspjelo = 0;
    }

    if (!uspjelo) {
        remove(privremena);
        printf("Greska: kanali nisu spremljeni, stara datoteka je ocuvana.\n");
        return 0;
    }
    return 1;
}

/* Pronalazi posljednju cijenu kanala koja je važila na zadani datum. */
Kanal *nadjiCijenu(ListaKanala *lista, int sifraKanala, Datum datum)
{
    Kanal *najnovija = NULL;

    for (size_t i = 0; i < lista->broj; i++) {
        Kanal *k = &lista->niz[i];
        if (k->sifraKanala != sifraKanala || !k->dostupan) {
            continue;
        }
        if (uporediDatume(k->datumPrimjene, datum) > 0) {
            continue;
        }
        if (najnovija == NULL ||
            uporediDatume(k->datumPrimjene, najnovija->datumPrimjene) >= 0) {
            najnovija = k;
        }
    }
    return najnovija;
}
