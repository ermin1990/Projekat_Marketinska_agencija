/* Klijenti i ugovori.
 * Zadužena osoba: Ermin Selimović (zadaci #5 i #10).
 *
 * Jedan zapis je jedan ugovor. Klijent s dva ugovora ima dva zapisa
 * s istom šifrom klijenta. Zapisi se povezuju preko polja id: kampanja
 * upućuje na ugovor preko polja ugovorId. */

#include "klijent.h"
#include "kampanja.h"
#include "unos.h"
#include "ucinak.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <ctype.h>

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

/* ===================== POMOĆNE FUNKCIJE ===================== */

/* Poređenje dva teksta bez obzira na velika i mala slova. */
static int jednakTekst(const char *prvi, const char *drugi)
{
    while (*prvi != '\0' && *drugi != '\0') {
        if (tolower((unsigned char)*prvi) != tolower((unsigned char)*drugi)) {
            return 0;
        }
        prvi++;
        drugi++;
    }
    return *prvi == '\0' && *drugi == '\0';
}

/* Provjerava sadrži li tekst traženi dio, bez obzira na velika slova. */
static int sadrziTekst(const char *tekst, const char *trazeno)
{
    size_t duzina = strlen(trazeno);

    if (duzina == 0) {
        return 1;
    }
    for (const char *p = tekst; *p != '\0'; p++) {
        size_t i = 0;
        while (i < duzina && p[i] != '\0' &&
               tolower((unsigned char)p[i]) == tolower((unsigned char)trazeno[i])) {
            i++;
        }
        if (i == duzina) {
            return 1;
        }
    }
    return 0;
}

/* Vraća najveću dosad dodijeljenu oznaku uvećanu za jedan. */
static int slijedeciId(ListaKlijenata *lista)
{
    int najveci = 0;

    for (size_t i = 0; i < lista->broj; i++) {
        if (lista->niz[i].id > najveci) {
            najveci = lista->niz[i].id;
        }
    }
    return najveci + 1;
}

/* Vraća najveću dosad korištenu šifru klijenta uvećanu za jedan. */
static int slijedecaSifra(ListaKlijenata *lista)
{
    int najveci = 0;

    for (size_t i = 0; i < lista->broj; i++) {
        if (lista->niz[i].sifraKlijenta > najveci) {
            najveci = lista->niz[i].sifraKlijenta;
        }
    }
    return najveci + 1;
}

/* Traži postoji li već ugovor s tim brojem ugovora (bez obzira na
 * velika slova). Vraća pokazivač na zapis ili NULL. */
static Klijent *nadjiPoBrojuUgovora(ListaKlijenata *lista,
                                    const char *brojUgovora, int osimId)
{
    for (size_t i = 0; i < lista->broj; i++) {
        Klijent *k = &lista->niz[i];
        if (k->id != osimId && jednakTekst(k->brojUgovora, brojUgovora)) {
            return k;
        }
    }
    return NULL;
}

/* Zbir vrijednosti svih ugovora jednog klijenta (iste šifre). */
static long ukupnoKlijenta(ListaKlijenata *lista, int sifraKlijenta)
{
    long ukupno = 0;

    for (size_t i = 0; i < lista->broj; i++) {
        if (lista->niz[i].sifraKlijenta == sifraKlijenta) {
            ukupno += lista->niz[i].vrijednost;
        }
    }
    return ukupno;
}

/* ===================== ISPIS ===================== */

static const char *nazivStanjaUgovora(StanjeUgovora stanje)
{
    return stanje == UGOVOR_ZATVOREN ? "zatvoren" : "otvoren";
}

/* Ispisuje jedan red tabele ugovora. */
static void prikaziRedUgovora(Podaci *podaci, const Klijent *k)
{
    long rasporedjeno = zbirBudzeta(&podaci->kampanje, k->id);

    printf("%6d  %5d  %-20s  ", k->id, k->sifraKlijenta, k->naziv);
    printf("%02d.%02d.%04d.-%02d.%02d.%04d.  ",
           k->pocetak.dan, k->pocetak.mjesec, k->pocetak.godina,
           k->kraj.dan, k->kraj.mjesec, k->kraj.godina);
    printf("%9ld,%02ld  ", k->vrijednost / 100, k->vrijednost % 100);
    printf("%-8s  %ld,%02ld\n", nazivStanjaUgovora(k->stanje),
           rasporedjeno / 100, rasporedjeno % 100);
}

/* Ispisuje kompletne podatke jednog ugovora, uključujući povezane
 * kampanje i neraspoređeni iznos (dio zadatka #10). */
static void prikaziUgovor(Podaci *podaci, const Klijent *k)
{
    long rasporedjeno = zbirBudzeta(&podaci->kampanje, k->id);
    int brojKampanja = 0;

    printf("Oznaka ugovora:      %d\n", k->id);
    printf("Šifra klijenta:      %d\n", k->sifraKlijenta);
    printf("Naziv klijenta:      %s\n", k->naziv);
    printf("Kontakt:             %s\n", k->kontakt);
    printf("Djelatnost:          %s\n", k->djelatnost);
    printf("Broj ugovora:        %s\n", k->brojUgovora);
    printf("Period važenja:      ");
    ispisiDatum(k->pocetak);
    printf(" - ");
    ispisiDatum(k->kraj);
    printf("\n");
    printf("Vrijednost ugovora:  ");
    ispisiIznos(k->vrijednost);
    printf("\n");
    printf("Stanje:              %s\n", nazivStanjaUgovora(k->stanje));
    printf("Raspoređeno:         ");
    ispisiIznos(rasporedjeno);
    printf("\n");
    printf("Neraspoređeno:       ");
    ispisiIznos(k->vrijednost - rasporedjeno);
    printf("\n");

    printf("Kampanje ugovora:\n");
    for (size_t i = 0; i < podaci->kampanje.broj; i++) {
        Kampanja *kam = &podaci->kampanje.niz[i];
        if (kam->ugovorId != k->id) {
            continue;
        }
        printf("  - %d: %s, budžet ", kam->id, kam->naziv);
        ispisiIznos(kam->budzet);
        printf("\n");
        brojKampanja++;
    }
    if (brojKampanja == 0) {
        printf("  (nema kampanja)\n");
    }
}

/* ===================== OPERACIJE ===================== */

/* Unosi broj ugovora koji mora biti jedinstven (pravilo zadatka #10). */
static void unesiJedinstveniBrojUgovora(ListaKlijenata *lista,
                                        const char *poruka,
                                        char *brojUgovora, int osimId)
{
    for (;;) {
        if (!unesiTekst(poruka, brojUgovora, DUZINA_TEKSTA)) {
            return;
        }
        if (nadjiPoBrojuUgovora(lista, brojUgovora, osimId) == NULL) {
            return;
        }
        printf("Ugovor s tim brojem već postoji, upišite drugi.\n");
    }
}

/* Dodaje novi ugovor. Korisnik može odustati prije potvrde. */
static void dodajUgovor(Podaci *podaci)
{
    ListaKlijenata *lista = &podaci->klijenti;
    Klijent novi = {0};
    Klijent *istiKlijent;

    printf("\n--- DODAVANJE UGOVORA ---\n");

    if (!unesiTekst("Naziv klijenta", novi.naziv, DUZINA_TEKSTA)) {
        return;
    }
    if (!unesiTekst("Kontakt (email ili telefon)", novi.kontakt, DUZINA_TEKSTA)) {
        return;
    }
    if (!unesiTekst("Djelatnost", novi.djelatnost, DUZINA_TEKSTA)) {
        return;
    }

    /* Šifra povezuje ugovore istog klijenta. Ako šifra već postoji,
     * prikazujemo kojem klijentu pripada. */
    printf("Nova šifra klijenta može biti %d.\n", slijedecaSifra(lista));
    if (!unesiBroj("Šifra klijenta", 1, NAJVECI_ID, &novi.sifraKlijenta)) {
        return;
    }
    istiKlijent = NULL;
    for (size_t i = 0; i < lista->broj; i++) {
        if (lista->niz[i].sifraKlijenta == novi.sifraKlijenta) {
            istiKlijent = &lista->niz[i];
            break;
        }
    }
    if (istiKlijent != NULL) {
        printf("Ta šifra već pripada klijentu %s. Novi ugovor istog klijenta.\n",
               istiKlijent->naziv);
    }

    unesiJedinstveniBrojUgovora(lista, "Broj ugovora", novi.brojUgovora, 0);
    if (novi.brojUgovora[0] == '\0') {
        return;
    }

    if (!unesiDatum("Datum početka", &novi.pocetak)) {
        return;
    }
    if (!unesiDatum("Datum završetka", &novi.kraj)) {
        return;
    }
    if (uporediDatume(novi.pocetak, novi.kraj) > 0) {
        printf("Početak ne smije biti poslije završetka, ugovor nije dodan.\n");
        return;
    }

    for (;;) {
        if (!unesiIznos("Vrijednost ugovora (KM)", &novi.vrijednost)) {
            return;
        }
        if (novi.vrijednost > 0) {
            break;
        }
        printf("Vrijednost mora biti pozitivna.\n");
    }

    novi.id = slijedeciId(lista);
    novi.stanje = UGOVOR_OTVOREN;

    printf("\nNOVI UGOVOR:\n");
    prikaziUgovor(podaci, &novi);

    if (!potvrdi("Sačuvati ugovor")) {
        printf("Ugovor nije dodan.\n");
        return;
    }
    if (!dodajUNiz(lista, novi)) {
        printf("Greska: nema dovoljno memorije, ugovor nije dodan.\n");
        return;
    }
    podaci->imaIzmjena = 1;
    printf("Ugovor %d je dodan.\n", novi.id);
}

/* Prikazuje sve ugovore kao tabelu. */
static void prikaziSveUgovore(Podaci *podaci)
{
    ListaKlijenata *lista = &podaci->klijenti;

    if (lista->broj == 0) {
        printf("\nNema ugovora. Prvo dodajte ugovor.\n");
        return;
    }
    printf("\n%-6s  %-5s  %-20s  %-23s  %-10s  %-8s  %s\n",
           "ID", "SIFRA", "NAZIV", "PERIOD", "VRIJEDNOST", "STANJE", "RASPOREĐENO");
    for (size_t i = 0; i < lista->broj; i++) {
        prikaziRedUgovora(podaci, &lista->niz[i]);
    }
    printf("Ukupno ugovora: %d\n", (int)lista->broj);
}

/* Pretraga ugovora po trajnoj oznaci, s kompletnim prikazom. */
static void pretragaUgovora(Podaci *podaci)
{
    int id;
    Klijent *k;

    if (podaci->klijenti.broj == 0) {
        printf("\nNema ugovora.\n");
        return;
    }
    if (!unesiBroj("Oznaka ugovora", 1, NAJVECI_ID, &id)) {
        return;
    }
    k = nadjiUgovor(&podaci->klijenti, id);
    if (k == NULL) {
        printf("Ugovor s oznakom %d ne postoji.\n", id);
        return;
    }
    printf("\n");
    prikaziUgovor(podaci, k);
}

/* Pomaže pri izmjeni: provjerava pravila zadatka #10 prije potvrde. */
static void izmijeniUgovor(Podaci *podaci)
{
    ListaKlijenata *lista = &podaci->klijenti;
    Klijent *k;
    Klijent nova;
    int izbor;
    int izmijenjeno = 0;

    if (lista->broj == 0) {
        printf("\nNema ugovora.\n");
        return;
    }
    if (!unesiBroj("Oznaka ugovora za izmjenu", 1, NAJVECI_ID, &izbor)) {
        return;
    }
    k = nadjiUgovor(lista, izbor);
    if (k == NULL) {
        printf("Ugovor s oznakom %d ne postoji.\n", izbor);
        return;
    }

    nova = *k;
    if (!unesiBroj("Šta mijenjate (1 naziv, 2 kontakt, 3 djelatnost, "
                   "4 broj ugovora, 5 period, 6 vrijednost, 0 ništa)",
                   0, 6, &izbor)) {
        return;
    }

    switch (izbor) {
    case 1:
        if (!unesiTekst("Novi naziv klijenta", nova.naziv, DUZINA_TEKSTA)) {
            return;
        }
        izmijenjeno = 1;
        break;
    case 2:
        if (!unesiTekst("Novi kontakt", nova.kontakt, DUZINA_TEKSTA)) {
            return;
        }
        izmijenjeno = 1;
        break;
    case 3:
        if (!unesiTekst("Nova djelatnost", nova.djelatnost, DUZINA_TEKSTA)) {
            return;
        }
        izmijenjeno = 1;
        break;
    case 4:
        unesiJedinstveniBrojUgovora(lista, "Novi broj ugovora",
                                    nova.brojUgovora, k->id);
        if (nova.brojUgovora[0] == '\0') {
            return;
        }
        if (!jednakTekst(nova.brojUgovora, k->brojUgovora)) {
            izmijenjeno = 1;
        }
        break;
    case 5:
        if (!unesiDatum("Novi datum početka", &nova.pocetak) ||
            !unesiDatum("Novi datum završetka", &nova.kraj)) {
            return;
        }
        izmijenjeno = 1;
        break;
    case 6:
        for (;;) {
            if (!unesiIznos("Nova vrijednost ugovora (KM)", &nova.vrijednost)) {
                return;
            }
            if (nova.vrijednost > 0) {
                break;
            }
            printf("Vrijednost mora biti pozitivna.\n");
        }
        izmijenjeno = 1;
        break;
    case 0:
        printf("Izmjena je otkazana.\n");
        return;
    }

    if (!izmijenjeno) {
        printf("Ništa nije promijenjeno.\n");
        return;
    }

    printf("\nSTARA VRIJEDNOST:\n");
    prikaziUgovor(podaci, k);
    printf("\nNOVA VRIJEDNOST:\n");
    prikaziUgovor(podaci, &nova);

    /* Pravila zadatka #10 prije potvrde. */
    if (uporediDatume(nova.pocetak, nova.kraj) > 0) {
        printf("\nPočetak ne smije biti poslije završetka. Izmjena je odbijena.\n");
        return;
    }
    for (size_t i = 0; i < podaci->kampanje.broj; i++) {
        Kampanja *kam = &podaci->kampanje.niz[i];
        if (kam->ugovorId != k->id) {
            continue;
        }
        if (uporediDatume(kam->pocetak, nova.pocetak) < 0 ||
            uporediDatume(kam->kraj, nova.kraj) > 0) {
            printf("\nKampanja %d bi izašla iz novog perioda ugovora. "
                   "Izmjena je odbijena.\n", kam->id);
            return;
        }
    }
    if (nova.vrijednost != k->vrijednost) {
        long budzetKampanja = zbirBudzeta(&podaci->kampanje, k->id);

        if (nova.vrijednost < budzetKampanja) {
            printf("\nUgovor ne smije pasti ispod zbira budžeta njegovih kampanja. ");
            printf("Kampanje koriste ");
            ispisiIznos(budzetKampanja);
            printf(", a vi ste upisali ");
            ispisiIznos(nova.vrijednost);
            printf(" — nedostaje ");
            ispisiIznos(budzetKampanja - nova.vrijednost);
            printf(". Izmjena je odbijena.\n");
            return;
        }
    }

    if (!potvrdi("Sačuvati izmjenu")) {
        printf("Izmjena je otkazana.\n");
        return;
    }
    *k = nova;
    podaci->imaIzmjena = 1;
    printf("Ugovor %d je izmijenjen.\n", k->id);
}

/* Briše ugovor. Ako ugovor ima kampanje, navesti koje sprečavaju
 * brisanje (zadatak #5). */
static void obrisiUgovor(Podaci *podaci)
{
    ListaKlijenata *lista = &podaci->klijenti;
    Klijent *k;
    int izbor;
    size_t pozicija = lista->broj;
    int brojKampanja = 0;

    if (lista->broj == 0) {
        printf("\nNema ugovora.\n");
        return;
    }
    if (!unesiBroj("Oznaka ugovora za brisanje", 1, NAJVECI_ID, &izbor)) {
        return;
    }
    k = nadjiUgovor(lista, izbor);
    if (k == NULL) {
        printf("Ugovor s oznakom %d ne postoji.\n", izbor);
        return;
    }

    for (size_t i = 0; i < podaci->kampanje.broj; i++) {
        Kampanja *kam = &podaci->kampanje.niz[i];
        if (kam->ugovorId != k->id) {
            continue;
        }
        printf("Ugovor ima kampanju %d: %s — sprečava brisanje.\n",
               kam->id, kam->naziv);
        brojKampanja++;
    }
    if (brojKampanja > 0) {
        printf("Brisanje nije moguće dok postoje kampanje ovog ugovora.\n");
        return;
    }

    printf("\nUGOVOR KOJI BRIŠETE:\n");
    prikaziUgovor(podaci, k);
    if (!potvrdi("Zaista obrisati ugovor")) {
        printf("Brisanje je otkazano.\n");
        return;
    }

    for (size_t i = 0; i < lista->broj; i++) {
        if (lista->niz[i].id == k->id) {
            pozicija = i;
            break;
        }
    }
    for (size_t i = pozicija; i < lista->broj - 1; i++) {
        lista->niz[i] = lista->niz[i + 1];
    }
    lista->broj--;
    podaci->imaIzmjena = 1;
    printf("Ugovor %d je obrisan.\n", izbor);
}

/* Filtriranje: po nazivu, djelatnosti ili periodu važenja. */
static void filtrirajUgovore(Podaci *podaci)
{
    ListaKlijenata *lista = &podaci->klijenti;
    Datum datum;
    char trazeno[DUZINA_TEKSTA];
    int izbor;
    int brojPronadjenih = 0;

    if (lista->broj == 0) {
        printf("\nNema ugovora.\n");
        return;
    }
    if (!unesiBroj("Filtriraj (1 naziv, 2 djelatnost, 3 važi na datum)",
                   1, 3, &izbor)) {
        return;
    }

    if (izbor == 3) {
        if (!unesiDatum("Datum", &datum)) {
            return;
        }
    } else {
        if (!unesiTekst(izbor == 1 ? "Naziv sadrži" : "Djelatnost sadrži",
                        trazeno, DUZINA_TEKSTA)) {
            return;
        }
    }

    printf("\nPRONAĐENI UGOVORI:\n");
    for (size_t i = 0; i < lista->broj; i++) {
        Klijent *k = &lista->niz[i];
        int odgovara = 0;

        switch (izbor) {
        case 1:
            odgovara = sadrziTekst(k->naziv, trazeno);
            break;
        case 2:
            odgovara = sadrziTekst(k->djelatnost, trazeno);
            break;
        case 3:
            odgovara = uporediDatume(k->pocetak, datum) <= 0 &&
                       uporediDatume(datum, k->kraj) <= 0;
            break;
        }
        if (odgovara) {
            prikaziRedUgovora(podaci, k);
            brojPronadjenih++;
        }
    }
    if (brojPronadjenih == 0) {
        printf("  (nema ugovora koji odgovaraju filteru)\n");
    } else {
        printf("Pronađeno ugovora: %d\n", brojPronadjenih);
    }
}

/* Poređenje za qsort: po nazivu klijenta. */
static int usporediNaziv(const void *prvi, const void *drugi)
{
    const Klijent *a = prvi;
    const Klijent *b = drugi;

    return strcmp(a->naziv, b->naziv);
}

/* Poređenje za qsort: po datumu početka ugovora. */
static int usporediPeriod(const void *prvi, const void *drugi)
{
    const Klijent *a = prvi;
    const Klijent *b = drugi;

    return uporediDatume(a->pocetak, b->pocetak);
}

/* Poređenje za qsort: po vrijednosti ugovora, od najveće. */
static int usporediVrijednost(const void *prvi, const void *drugi)
{
    const Klijent *a = prvi;
    const Klijent *b = drugi;

    if (a->vrijednost > b->vrijednost) {
        return -1;
    }
    if (a->vrijednost < b->vrijednost) {
        return 1;
    }
    return 0;
}

/* Niz koji uspoređuje po ukupnoj vrijednosti klijenta (zadatak #10). */
static ListaKlijenata *listaZaUkupno;

static int usporediUkupnoKlijenta(const void *prvi, const void *drugi)
{
    const Klijent *a = prvi;
    const Klijent *b = drugi;
    long ukupnoA = ukupnoKlijenta(listaZaUkupno, a->sifraKlijenta);
    long ukupnoB = ukupnoKlijenta(listaZaUkupno, b->sifraKlijenta);

    if (ukupnoA > ukupnoB) {
        return -1;
    }
    if (ukupnoA < ukupnoB) {
        return 1;
    }
    return 0;
}

/* Sortiranje: po nazivu, periodu, vrijednosti ugovora ili ukupnoj
 * vrijednosti svih ugovora klijenta. Sortira niz na mjestu. */
static void sortirajUgovore(Podaci *podaci)
{
    ListaKlijenata *lista = &podaci->klijenti;
    int izbor;

    if (lista->broj < 2) {
        printf("\nNema dovoljno ugovora za sortiranje.\n");
        return;
    }
    if (!unesiBroj("Sortiraj (1 naziv, 2 početak, 3 vrijednost ugovora, "
                   "4 ukupna vrijednost klijenta)", 1, 4, &izbor)) {
        return;
    }

    switch (izbor) {
    case 1:
        qsort(lista->niz, lista->broj, sizeof(Klijent), usporediNaziv);
        break;
    case 2:
        qsort(lista->niz, lista->broj, sizeof(Klijent), usporediPeriod);
        break;
    case 3:
        qsort(lista->niz, lista->broj, sizeof(Klijent), usporediVrijednost);
        break;
    case 4:
        listaZaUkupno = lista;
        qsort(lista->niz, lista->broj, sizeof(Klijent), usporediUkupnoKlijenta);
        break;
    }
    podaci->imaIzmjena = 1;
    printf("\nUGOVORI POSLIJE SORTIRANJA:\n");
    prikaziSveUgovore(podaci);
}

/* Zatvara ugovor samo ako su sve njegove kampanje završene, uz prikaz
 * razlike ugovorenog i utrošenog iznosa (zadatak #10). */
static void zatvoriUgovor(Podaci *podaci)
{
    Klijent *k;
    int izbor;
    long utroseno = 0;
    int brojKampanja = 0;

    if (podaci->klijenti.broj == 0) {
        printf("\nNema ugovora.\n");
        return;
    }
    if (!unesiBroj("Oznaka ugovora za zatvaranje", 1, NAJVECI_ID, &izbor)) {
        return;
    }
    k = nadjiUgovor(&podaci->klijenti, izbor);
    if (k == NULL) {
        printf("Ugovor s oznakom %d ne postoji.\n", izbor);
        return;
    }
    if (k->stanje == UGOVOR_ZATVOREN) {
        printf("Ugovor %d je već zatvoren.\n", k->id);
        return;
    }

    if (!sveKampanjeZavrsene(&podaci->kampanje, k->id)) {
        printf("Ugovor se ne može zatvoriti dok postoje kampanje koje nisu "
               "završene:\n");
        for (size_t i = 0; i < podaci->kampanje.broj; i++) {
            Kampanja *kam = &podaci->kampanje.niz[i];
            if (kam->ugovorId != k->id || kam->stanje == KAMPANJA_ZAVRSENA) {
                continue;
            }
            printf("  - kampanja %d: %s (nije završena)\n", kam->id, kam->naziv);
            brojKampanja++;
        }
        if (brojKampanja == 0) {
            printf("  (nema kampanja)\n");
        }
        return;
    }

    for (size_t i = 0; i < podaci->kampanje.broj; i++) {
        Kampanja *kam = &podaci->kampanje.niz[i];
        if (kam->ugovorId != k->id) {
            continue;
        }
        for (size_t j = 0; j < podaci->oglasi.broj; j++) {
            Oglas *o = &podaci->oglasi.niz[j];
            if (o->kampanjaId == kam->id) {
                utroseno += trosakOglasa(podaci, o->id);
            }
        }
        brojKampanja++;
    }

    printf("\nUgovoreno:   ");
    ispisiIznos(k->vrijednost);
    printf("\nUtrošeno:    ");
    ispisiIznos(utroseno);
    printf("\nRazlika:     ");
    ispisiIznos(k->vrijednost - utroseno);
    printf("\n");

    if (!potvrdi("Zatvoriti ugovor")) {
        printf("Ugovor ostaje otvoren.\n");
        return;
    }
    k->stanje = UGOVOR_ZATVOREN;
    podaci->imaIzmjena = 1;
    printf("Ugovor %d je zatvoren.\n", k->id);
}

/* ===================== MENI ===================== */

/* Podmeni klijenata i ugovora. */
static void meniKlijentiRadi(Podaci *podaci)
{
    int izbor;

    do {
        printf("\n--- KLIJENTI I UGOVORI ---\n");
        printf("1. Dodaj ugovor\n");
        printf("2. Prikaži sve ugovore\n");
        printf("3. Pretraga ugovora po oznaci\n");
        printf("4. Izmijeni ugovor\n");
        printf("5. Obriši ugovor\n");
        printf("6. Filtriranje ugovora\n");
        printf("7. Sortiranje ugovora\n");
        printf("8. Zatvori ugovor\n");
        printf("0. Nazad na glavni meni\n");

        if (!unesiBroj("Izbor", 0, 8, &izbor)) {
            return;
        }

        switch (izbor) {
        case 1:
            dodajUgovor(podaci);
            break;
        case 2:
            prikaziSveUgovore(podaci);
            break;
        case 3:
            pretragaUgovora(podaci);
            break;
        case 4:
            izmijeniUgovor(podaci);
            break;
        case 5:
            obrisiUgovor(podaci);
            break;
        case 6:
            filtrirajUgovore(podaci);
            break;
        case 7:
            sortirajUgovore(podaci);
            break;
        case 8:
            zatvoriUgovor(podaci);
            break;
        case 0:
            printf("\nVraćam se na glavni meni.\n");
            break;
        }
    } while (izbor != 0);
}

