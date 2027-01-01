#include "klijent.h"
#include "unos.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

static int procitajTekst(const char *poruka, char *text,int duzina){
    printf("%s", poruka);
    if(fgets(text, duzina, stdin) == NULL){
        return 0;
    }
    text[strcspn(text, "\n")] = '\0'; 
    return 1;
}

static void dodajUgovor(Podaci *podaci){
    
    Klijent novi = {0};

    (void)podaci;
    printf("\n--- DODAVANJE UGOVORA ---\n");

    printf("\nNovi tekst");

    

    if(!procitajTekst("Naziv klijenta: ", novi.naziv, sizeof(novi.naziv))){
        return;
    }
        if (!procitajTekst("Kontakt (email ili telefon): ", novi.kontakt, sizeof(novi.kontakt))) {
        return;
    }
    if (!procitajTekst("Djelatnost: ", novi.djelatnost, sizeof(novi.djelatnost))) {
        return;
    }
    if (!procitajTekst("Broj ugovora: ", novi.brojUgovora, sizeof(novi.brojUgovora))) {
        return;
    }
    
    printf("\nUpisano:\n");
    printf("Naziv: %s\n", novi.naziv);
    printf("Kontakt: %s\n", novi.kontakt);
    printf("Djelatnost: %s\n", novi.djelatnost);
    printf("Broj ugovora: %s\n", novi.brojUgovora);
}

static void meniKlijentiRadi(Podaci *podaci);

void meniKlijenti(Podaci *podaci)
{
    meniKlijentiRadi(podaci);
}

/* ===================== DATOTEKA ===================== */

#define DUZINA_REDA 256
#define NAJVECI_ID 1000000
#define NAJVECI_IZNOS 99999999999L

static int razdvojiRed(char *red, char *polja[], int najvise);

static const char *ZAGLAVLJE =
    "id\tsifraKlijenta\tnaziv\tkontakt\tdjelatnost\t"
    "brojUgovora\tpocetakDan\tpocetakMjesec\tpocetakGodina\t"
    "krajDan\tkrajMjesec\tkrajGodina\tvrijednost\tstanje";

/* Skida znak novog reda s kraja reda. */
static void ukloniNoviRed(char *red)
{
    red[strcspn(red, "\n")] = '\0';
}

/* Čita cijeli broj iz teksta uz strtol. Vraća 1 ako je broj ispravan
 * i unutar raspona. */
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

/* Kopira tekst iz datoteke u polje. Vraća 1 ako je tekst dobar. */
static int kopirajTekst(const char *izvor, char *odrediste)
{
    if (izvor[0] == '\0' || strlen(izvor) >= DUZINA_TEKSTA) {
        return 0;
    }
    strcpy(odrediste, izvor);
    return 1;
}

/* Dodaje zapis u dinamički niz, uz realloc u privremeni pokazivač.
 * Vraća 1 ako je uspjelo. */
static int dodajUNiz(ListaKlijenata *lista, Klijent zapis)
{
    Klijent *noviNiz;
    size_t noviKapacitet;

    if (lista->broj == lista->kapacitet) {
        noviKapacitet = lista->kapacitet == 0 ? 8 : lista->kapacitet * 2;
        noviNiz = realloc(lista->niz, noviKapacitet * sizeof(Klijent));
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

/* Pretvara jedan red datoteke u klijenta. Vraća NULL ako je red ispravan,
 * inače tekst greške. */
static const char *pretvoriRed(char *red, Klijent *k)
{
    char *polja[14];
    long broj;
    int ucitano;

    ucitano = razdvojiRed(red, polja, 14);
    if (ucitano != 14) {
        return "pogrešan broj polja";
    }

    if (!procitajBroj(polja[0], 1, NAJVECI_ID, &broj)) {
        return "pogrešan id";
    }
    k->id = (int)broj;

    if (!procitajBroj(polja[1], 1, NAJVECI_ID, &broj)) {
        return "pogrešna šifra klijenta";
    }
    k->sifraKlijenta = (int)broj;

    if (!kopirajTekst(polja[2], k->naziv)) {
        return "naziv je prazan ili predug";
    }
    if (!kopirajTekst(polja[3], k->kontakt)) {
        return "kontakt je prazan ili predug";
    }
    if (!kopirajTekst(polja[4], k->djelatnost)) {
        return "djelatnost je prazna ili preduga";
    }
    if (!kopirajTekst(polja[5], k->brojUgovora)) {
        return "broj ugovora je prazan ili predug";
    }

    if (!procitajBroj(polja[6], 1, 31, &broj)) {
        return "pogrešan dan početka";
    }
    k->pocetak.dan = (int)broj;
    if (!procitajBroj(polja[7], 1, 12, &broj)) {
        return "pogrešan mjesec početka";
    }
    k->pocetak.mjesec = (int)broj;
    if (!procitajBroj(polja[8], 1900, 2100, &broj)) {
        return "pogrešna godina početka";
    }
    k->pocetak.godina = (int)broj;
    if (!datumPostoji(k->pocetak)) {
        return "datum početka ne postoji";
    }

    if (!procitajBroj(polja[9], 1, 31, &broj)) {
        return "pogrešan dan kraja";
    }
    k->kraj.dan = (int)broj;
    if (!procitajBroj(polja[10], 1, 12, &broj)) {
        return "pogrešan mjesec kraja";
    }
    k->kraj.mjesec = (int)broj;
    if (!procitajBroj(polja[11], 1900, 2100, &broj)) {
        return "pogrešna godina kraja";
    }
    k->kraj.godina = (int)broj;
    if (!datumPostoji(k->kraj)) {
        return "datum kraja ne postoji";
    }

    if (!procitajBroj(polja[12], 0, NAJVECI_IZNOS, &broj)) {
        return "pogrešna vrijednost ugovora";
    }
    k->vrijednost = broj;

    if (!procitajBroj(polja[13], 0, 1, &broj)) {
        return "pogrešno stanje ugovora";
    }
    k->stanje = (StanjeUgovora)broj;

    return NULL;
}

/* Razdvaja red datoteke po tabulatorima. Vraća broj polja. */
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

/* Podmeni klijenata: dodavanje, pregled i povratak na glavni meni. */
static void meniKlijentiRadi(Podaci *podaci)
{
    char red[100] = "";
    char *kraj;
    long izbor;

    do {
    printf("\n--- KLIJENTI I UGOVORI ---\n");
    printf("1. Dodaj ugovor\n");
    printf("2. Prikaži sve ugovore\n");
    printf("0. Nazad na glavni meni\n");

    printf("Izbor > ");
    if(fgets(red, sizeof(red), stdin) == NULL){
        return;
    }

    izbor = strtol(red, &kraj, 10);

    if (kraj == red || (*kraj != '\n' && *kraj != '\r'))
    {
        izbor = -1;
    }
    
    switch (izbor) {
    case 1:
        dodajUgovor(podaci);
        break;
    case 2:
        printf("\nPrikaz ugovora: još u izradi.\n");
        break;
    case 0:
        printf("\nVraćam se na glavni meni.\n");
        break;
    default:
        printf("\nTa opcija ne postoji. Unesite 0, 1 ili 2.\n");
        break;
    }
    }while(izbor != 0);
}

/* Traži ugovor po trajnoj oznaci. Vraća pokazivač na zapis ili NULL. */
Klijent *nadjiUgovor(ListaKlijenata *lista, int id)
{
    for (size_t i = 0; i < lista->broj; i++) {
        if (lista->niz[i].id == id) {
            return &lista->niz[i];
        }
    }
    return NULL;
}

/* Učitava redove datoteke u niz. Vraća broj neispravnih redova. */
static int ucitajRedove(FILE *datoteka, ListaKlijenata *lista)
{
    char red[DUZINA_REDA];
    int brojReda = 1;
    int brojGresaka = 0;

    while (fgets(red, sizeof(red), datoteka) != NULL) {
        Klijent k = {0};
        const char *greska = NULL;

        brojReda++;
        ukloniNoviRed(red);
        if (red[0] == '\0') {
            continue;
        }

        greska = pretvoriRed(red, &k);
        if (greska == NULL && nadjiUgovor(lista, k.id) != NULL) {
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

/* Učitava klijente iz datoteke. Ako datoteka ne postoji, pravi praznu.
 * Ako ima ijedan neispravan red, ništa ne učitava. Vraća 1 ako je uspjelo. */
int ucitajKlijente(ListaKlijenata *lista, const char *putanja)
{
    FILE *datoteka = fopen(putanja, "r");
    char red[DUZINA_REDA];
    int brojGresaka;

    lista->niz = NULL;
    lista->broj = 0;
    lista->kapacitet = 0;

    if (datoteka == NULL) {
        printf("Datoteka %s ne postoji, kreiram praznu.\n", putanja);
        return sacuvajKlijente(lista, putanja);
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

/* Sprema klijente prvo u privremenu datoteku (.tmp), pa je tek onda
 * preimenuje. Ako spremanje ne uspije, stara datoteka ostaje netaknuta. */
int sacuvajKlijente(ListaKlijenata *lista, const char *putanja)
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
        Klijent *k = &lista->niz[i];
        if (fprintf(datoteka,
                    "%d\t%d\t%s\t%s\t%s\t%s\t%d\t%d\t%d\t%d\t%d\t%d\t%ld\t%d\n",
                    k->id, k->sifraKlijenta, k->naziv, k->kontakt,
                    k->djelatnost, k->brojUgovora,
                    k->pocetak.dan, k->pocetak.mjesec, k->pocetak.godina,
                    k->kraj.dan, k->kraj.mjesec, k->kraj.godina,
                    k->vrijednost, (int)k->stanje) < 0) {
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
        printf("Greska: klijenti nisu spremljeni, stara datoteka je ocuvana.\n");
        return 0;
    }
    return 1;
}

