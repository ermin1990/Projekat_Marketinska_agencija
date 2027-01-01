#include "kampanja.h"
#include "klijent.h"
#include "oglas.h"
#include "unos.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#define POCETNI_KAPACITET 8
#define DUZINA_REDA 1024
#define BROJ_POLJA 12
#define NAJVECI_ID 1000000
#define NAJVECI_IZNOS 99999999999L

static const char ZAGLAVLJE[] =
    "id\tugovorId\tnaziv\tcilj\tpocetakDan\tpocetakMjesec\tpocetakGodina\t"
    "krajDan\tkrajMjesec\tkrajGodina\tbudzet\tstanje";


/* ===================== LISTA KAMPANJA ===================== */

// Vraca sljedecu slobodnu oznaku: najveci postojeci id + 1
static int sljedeciId(ListaKampanja *lista)
{
    int najveci = 0;

    for (size_t i = 0; i < lista->broj; i++)
    {
        if (lista->niz[i].id > najveci)
        {
            najveci = lista->niz[i].id;
        }
    }
    return najveci + 1;
}

// Dodaje kampanju na kraj niza. Prvi put malloc, kasnije realloc kad nestane mjesta
static int dodajUNiz(ListaKampanja *lista, Kampanja zapis)
{
    size_t noviKapacitet;
    Kampanja *novi;

    if (lista->niz == NULL)
    {
        lista->niz = malloc(POCETNI_KAPACITET * sizeof(Kampanja));
        if (lista->niz == NULL)
        {
            return 0;
        }
        lista->broj = 0;
        lista->kapacitet = POCETNI_KAPACITET;
    }

    if (lista->broj == lista->kapacitet)
    {
        // provjera velicine prije mnozenja
        if (lista->kapacitet > SIZE_MAX / 2 / sizeof(Kampanja))
        {
            return 0;
        }
        noviKapacitet = lista->kapacitet * 2;
        // rezultat realloc-a ide u privremeni pokazivac, da stari podaci ne propadnu
        novi = realloc(lista->niz, noviKapacitet * sizeof(Kampanja));
        if (novi == NULL)
        {
            return 0;
        }
        lista->niz = novi;
        lista->kapacitet = noviKapacitet;
    }

    lista->niz[lista->broj] = zapis;
    lista->broj++;
    return 1;
}

// Trazi kampanju po id-u. Vraca pokazivac na nju ili NULL
Kampanja *nadjiKampanju(ListaKampanja *lista, int id)
{
    for (size_t i = 0; i < lista->broj; i++)
    {
        if (lista->niz[i].id == id)
        {
            return &lista->niz[i];
        }
    }
    return NULL;
}

// Zbir budzeta svih kampanja jednog ugovora
long zbirBudzeta(ListaKampanja *lista, int ugovorId)
{
    long zbir = 0;

    for (size_t i = 0; i < lista->broj; i++)
    {
        if (lista->niz[i].ugovorId == ugovorId)
        {
            zbir = zbir + lista->niz[i].budzet;
        }
    }
    return zbir;
}

// Vraca 1 ako su sve kampanje ugovora zavrsene (treba modulu Klijenti pri zatvaranju ugovora)
int sveKampanjeZavrsene(ListaKampanja *lista, int ugovorId)
{
    for (size_t i = 0; i < lista->broj; i++)
    {
        if (lista->niz[i].ugovorId == ugovorId && lista->niz[i].stanje != KAMPANJA_ZAVRSENA)
        {
            return 0;
        }
    }
    return 1;//
}

// Oslobadja memoriju niza (poziva se na kraju programa)
void oslobodiKampanje(ListaKampanja *lista)
{
    free(lista->niz);
    lista->niz = NULL;
    lista->broj = 0;
    lista->kapacitet = 0;
}


/* ===================== CITANJE IZ DATOTEKE ===================== */

// Brise znak za novi red s kraja teksta
static void ukloniNoviRed(char *tekst)
{
    int i = 0;

    while (tekst[i] != '\0' && tekst[i] != '\n' && tekst[i] != '\r')
    {
        i++;
    }
    tekst[i] = '\0';
}

// Vraca 1 ako red nije stao u niz (nema ga cijelog)
static int redJePredug(const char *red, size_t velicina)
{
    size_t duzina = strlen(red);

    return duzina == velicina - 1 && red[duzina - 1] != '\n';
}

// Razdvaja red na polja po tabulatoru. Vraca koliko ima polja
static int razdvojiRed(char *red, char *polja[], int najviseP)
{
    int brojPolja = 1;

    polja[0] = red;
    for (int i = 0; red[i] != '\0'; i++)
    {
        if (red[i] == '\t')
        {
            red[i] = '\0';
            if (brojPolja < najviseP)
            {
                polja[brojPolja] = &red[i + 1];
            }
            brojPolja++;
        }
    }
    return brojPolja;
}

// Pretvara tekst u cijeli broj i provjerava raspon. Vraca 1 ako je sve u redu
static int procitajBroj(const char *tekst, long najmanji, long najveci, long *broj)
{
    char *kraj;
    long vrijednost;

    if (tekst[0] == '\0')
    {
        return 0;
    }
    vrijednost = strtol(tekst, &kraj, 10);
    if (*kraj != '\0' || vrijednost < najmanji || vrijednost > najveci)
    {
        return 0;
    }
    *broj = vrijednost;
    return 1;
}

// Cita datum iz tri polja (dan, mjesec, godina). Vraca 1 ako datum postoji
static int procitajDatum(const char *dan, const char *mjesec, const char *godina, Datum *datum)
{
    long d, m, g;

    if (!procitajBroj(dan, 1, 31, &d) || !procitajBroj(mjesec, 1, 12, &m) ||
        !procitajBroj(godina, 1900, 2100, &g))
    {
        return 0;
    }
    datum->dan = (int)d;
    datum->mjesec = (int)m;
    datum->godina = (int)g;
    return datumPostoji(*datum);
}

// Kopira tekst u niz znakova. Vraca 0 ako je tekst prazan ili predug
static int kopirajTekst(const char *izvor, char *odrediste)
{
    if (strlen(izvor) == 0 || strlen(izvor) >= DUZINA_TEKSTA)
    {
        return 0;
    }
    strcpy(odrediste, izvor);
    return 1;
}

// Pretvara jedan red datoteke u kampanju. Vraca NULL ako je red ispravan, a inace opis greske
static const char *pretvoriRed(char *red, Kampanja *k)
{
    char *polja[BROJ_POLJA];
    long b;

    if (razdvojiRed(red, polja, BROJ_POLJA) != BROJ_POLJA)
    {
        return "pogresan broj polja";
    }
    if (!procitajBroj(polja[0], 1, NAJVECI_ID, &b))
    {
        return "neispravan id";
    }
    k->id = (int)b;
    if (!procitajBroj(polja[1], 1, NAJVECI_ID, &b))
    {
        return "neispravan id ugovora";
    }
    k->ugovorId = (int)b;
    if (!kopirajTekst(polja[2], k->naziv))if
    {
        return "naziv je prazan ili predug";
    }
    if (!kopirajTekst(polja[3], k->cilj))
    {
        return "cilj je prazan ili predug";
    }
    if (!procitajDatum(polja[4], polja[5], polja[6], &k->pocetak))
    {
        return "neispravan datum pocetka";
    }
    if (!procitajDatum(polja[7], polja[8], polja[9], &k->kraj))
    {
        return "neispravan datum kraja";
    }
    if (uporediDatume(k->pocetak, k->kraj) > 0)
    {
        return "kraj kampanje je prije pocetka";
    }
    if (!procitajBroj(polja[10], 0, NAJVECI_IZNOS, &b))
    {
        return "neispravan budzet";
    }
    k->budzet = b;
    if (!procitajBroj(polja[11], 0, 2, &b))
    {
        return "neispravno stanje (treba 0, 1 ili 2)";
    }
    k->stanje = (StanjeKampanje)b;
    return NULL;
}

// Cita sve redove s kampanjama. Za svaki neispravan red ispise broj reda. Vraca broj gresaka
static int ucitajRedove(FILE *datoteka, ListaKampanja *lista)
{
    char red[DUZINA_REDA];
    Kampanja k = {0};
    const char *greska;
    int brojReda = 1;
    int brojGresaka = 0;
    int znak;

    while (fgets(red, sizeof(red), datoteka) != NULL)
    {
        brojReda++;
        if (redJePredug(red, sizeof(red)))
        {
            greska = "red je predug";
            znak = fgetc(datoteka);
            while (znak != '\n' && znak != EOF)
            {
                znak = fgetc(datoteka);
            }
        }
        else
        {
            ukloniNoviRed(red);
            greska = pretvoriRed(red, &k);
            if (greska == NULL && nadjiKampanju(lista, k.id) != NULL)
            {
                greska = "id se ponavlja";
            }
            if (greska == NULL && !dodajUNiz(lista, k))
            {
                greska = "nema dovoljno memorije";
            }
        }
        if (greska != NULL)
        {
            printf("Greska u redu %d: %s.\n", brojReda, greska);
            brojGresaka++;
        }
    }
    return brojGresaka;
}

// Ucitava kampanje iz datoteke. Ako datoteka ne postoji, pravi praznu.
// Ako ima ijedan neispravan red, ne ucitava nista i ne dira datoteku. Vraca 1 ako je uspjelo
int ucitajKampanje(ListaKampanja *lista, const char *putanja)
{
    FILE *datoteka = fopen(putanja, "r");
    char red[DUZINA_REDA];
    int brojGresaka;

    lista->broj = 0;
    if (datoteka == NULL)
    {
        printf("Datoteka %s ne postoji, kreiram praznu.\n", putanja);
        return sacuvajKampanje(lista, putanja);
    }
    if (fgets(red, sizeof(red), datoteka) == NULL)
    {
        fclose(datoteka);
        return 1;
    }
    ukloniNoviRed(red);
    if (strcmp(red, ZAGLAVLJE) != 0)
    {
        printf("Greska u redu 1: zaglavlje datoteke nije ispravno.\n");
        fclose(datoteka);
        return 0;
    }

    brojGresaka = ucitajRedove(datoteka, lista);
    fclose(datoteka);
    if (brojGresaka > 0)
    {
        printf("Datoteka %s ima gresaka (%d). Nista nije ucitano.\n", putanja, brojGresaka);
        lista->broj = 0;
        return 0;
    }
    return 1;
}


/* ===================== SPREMANJE U DATOTEKU ===================== */

// Sprema kampanje prvo u privremenu datoteku (.tmp), pa je tek onda preimenuje.
// Ako spremanje ne uspije, stara datoteka ostaje netaknuta. Vraca 1 ako je uspjelo
int sacuvajKampanje(ListaKampanja *lista, const char *putanja)
{
    char privremena[256];
    FILE *datoteka;
    int uspjelo = 1;

    if (strlen(putanja) > 200)
    {
        printf("Putanja je predugacka.\n");
        return 0;
    }
    strcpy(privremena, putanja);
    strcat(privremena, ".tmp");

    datoteka = fopen(privremena, "w");
    if (datoteka == NULL)
    {
        printf("Greska: ne mogu napraviti %s. Postoji li mapa podaci?\n", privremena);
        return 0;
    }

    if (fprintf(datoteka, "%s\n", ZAGLAVLJE) < 0)
    {
        uspjelo = 0;
    }
    for (size_t i = 0; i < lista->broj; i++)
    {
        Kampanja *k = &lista->niz[i];
        if (fprintf(datoteka, "%d\t%d\t%s\t%s\t%d\t%d\t%d\t%d\t%d\t%d\t%ld\t%d\n",
                    k->id, k->ugovorId, k->naziv, k->cilj,
                    k->pocetak.dan, k->pocetak.mjesec, k->pocetak.godina,
                    k->kraj.dan, k->kraj.mjesec, k->kraj.godina,
                    k->budzet, (int)k->stanje) < 0)
        {
            uspjelo = 0;
        }
    }
    if (fclose(datoteka) != 0)
    {
        uspjelo = 0;
    }
    if (uspjelo && rename(privremena, putanja) != 0)
    {
        uspjelo = 0;
    }

    if (!uspjelo)
    {
        remove(privremena);
        printf("Greska: kampanje nisu spremljene, stara datoteka je ocuvana.\n");
        return 0;
    }
    return 1;
}


/* ===================== OGLASI KAMPANJE ===================== */

// Broj svih oglasa koji pripadaju kampanji
static int brojOglasaKampanje(Podaci *podaci, int kampanjaId)
{
    int broj = 0;

    for (size_t i = 0; i < podaci->oglasi.broj; i++)
    {
        if (podaci->oglasi.niz[i].kampanjaId == kampanjaId)
        {
            broj++;
        }
    }
    return broj;
}

// Broj oglasa kampanje koji nisu ni zavrseni ni otkazani
static int brojOtvorenihOglasa(Podaci *podaci, int kampanjaId)
{
    int broj = 0;

    for (size_t i = 0; i < podaci->oglasi.broj; i++)
    {
        Oglas *o = &podaci->oglasi.niz[i];
        if (o->kampanjaId == kampanjaId &&
            (o->stanje == OGLAS_PLANIRAN || o->stanje == OGLAS_AKTIVAN))
        {
            broj++;
        }
    }
    return broj;
}

// Vraca 1 ako svi oglasi kampanje (osim otkazanih) ostaju unutar novog perioda
static int oglasiSuUnutarPerioda(Podaci *podaci, int kampanjaId, Datum pocetak, Datum kraj)
{
    for (size_t i = 0; i < podaci->oglasi.broj; i++)
    {
        Oglas *o = &podaci->oglasi.niz[i];
        if (o->kampanjaId == kampanjaId && o->stanje != OGLAS_OTKAZAN)
        {
            if (uporediDatume(o->pocetak, pocetak) < 0 || uporediDatume(o->kraj, kraj) > 0)
            {
                printf("Oglas %d bi izasao iz perioda kampanje.\n", o->id);
                return 0;
            }
        }
    }
    return 1;
}


/* ===================== ISPIS ===================== */

// Stanje kampanje kao rijec
static const char *nazivStanja(StanjeKampanje stanje)
{
    switch (stanje)
    {
    case KAMPANJA_NACRT:
        return "nacrt";
    case KAMPANJA_AKTIVNA:
        return "aktivna";
    default:
        return "zavrsena";
    }
}

// Ispisuje kampanju u jednom redu
static void ispisiRedKampanje(Podaci *podaci, Kampanja *k)
{
    long rasporedjeno = zbirLimita(&podaci->oglasi, k->id);

    printf("%d | ugovor %d | %s | ", k->id, k->ugovorId, k->naziv);
    ispisiDatum(k->pocetak);
    printf(" - ");
    ispisiDatum(k->kraj);
    printf(" | %s | budzet ", nazivStanja(k->stanje));
    ispisiIznos(k->budzet);
    printf(", rasporedjeno ");
    ispisiIznos(rasporedjeno);
    printf(", slobodno ");
    ispisiIznos(k->budzet - rasporedjeno);
    printf("\n");
}

// Ispisuje sve podatke o kampanji, svaki u svom redu
static void ispisiKampanju(Podaci *podaci, Kampanja *k)
{
    long rasporedjeno = zbirLimita(&podaci->oglasi, k->id);

    printf("Id: %d\n", k->id);
    printf("Ugovor (id): %d\n", k->ugovorId);
    printf("Naziv: %s\n", k->naziv);
    printf("Cilj: %s\n", k->cilj);
    printf("Period: ");
    ispisiDatum(k->pocetak);
    printf(" - ");
    ispisiDatum(k->kraj);
    printf("\nBudzet: ");
    ispisiIznos(k->budzet);
    printf("\nRasporedjeno na oglase: ");
    ispisiIznos(rasporedjeno);
    printf("\nNerasporedjeno: ");
    ispisiIznos(k->budzet - rasporedjeno);
    printf("\nStanje: %s\n", nazivStanja(k->stanje));
}


/* ===================== PRAVILA ===================== */

// Provjerava period kampanje: kraj nije prije pocetka, period je unutar ugovora
// i svi oglasi kampanje ostaju unutar perioda. Vraca 1 ako je sve u redu
static int provjeriPeriod(Podaci *podaci, Kampanja *k)
{
    Klijent *ugovor = nadjiUgovor(&podaci->klijenti, k->ugovorId);

    if (ugovor == NULL)
    {
        printf("Ugovor ne postoji.\n");
        return 0;
    }
    if (uporediDatume(k->pocetak, k->kraj) > 0)
    {
        printf("Kraj kampanje ne moze biti prije pocetka.\n");
        return 0;
    }
    if (uporediDatume(k->pocetak, ugovor->pocetak) < 0 || uporediDatume(k->kraj, ugovor->kraj) > 0)
    {
        printf("Period kampanje mora biti unutar perioda ugovora (");
        ispisiDatum(ugovor->pocetak);
        printf(" - ");
        ispisiDatum(ugovor->kraj);
        printf(").\n");
        return 0;
    }
    return oglasiSuUnutarPerioda(podaci, k->id, k->pocetak, k->kraj);
}

// Provjerava budzet kampanje: veci je od nule, zbir budzeta ugovora ne prelazi ugovoreni
// iznos i budzet nije manji od iznosa vec rasporedjenog na oglase. Vraca 1 ako je sve u redu
static int provjeriBudzet(Podaci *podaci, Kampanja *k)
{
    Klijent *ugovor = nadjiUgovor(&podaci->klijenti, k->ugovorId);
    Kampanja *stara = nadjiKampanju(&podaci->kampanje, k->id);
    long ostali;
    long rasporedjeno;

    if (k->budzet <= 0)
    {
        printf("Budzet mora biti veci od 0.\n");
        return 0;
    }
    if (ugovor == NULL)
    {
        printf("Ugovor ne postoji.\n");
        return 0;
    }

    ostali = zbirBudzeta(&podaci->kampanje, k->ugovorId);
    if (stara != NULL)
    {
        ostali = ostali - stara->budzet;
    }
    if (ostali + k->budzet > ugovor->vrijednost)
    {
        printf("Nedostaje ");
        ispisiIznos(ostali + k->budzet - ugovor->vrijednost);
        printf(" slobodnog novca na ugovoru.\n");
        return 0;
    }

    rasporedjeno = zbirLimita(&podaci->oglasi, k->id);
    if (k->budzet < rasporedjeno)
    {
        printf("Budzet ne moze biti manji od vec rasporedjenog iznosa (");
        ispisiIznos(rasporedjeno);
        printf(").\n");
        return 0;
    }
    return 1;
}

// Vraca 1 ako je aktivnoj kampanji ostalo manje od 10 % nerasporedjenog budzeta
static int imaMaloBudzeta(Podaci *podaci, Kampanja *k)
{
    long slobodno = k->budzet - zbirLimita(&podaci->oglasi, k->id);

    return k->stanje == KAMPANJA_AKTIVNA && k->budzet > 0 && slobodno * 10 < k->budzet;
}

// Ispisuje upozorenje ako je kampanji ostalo malo nerasporedjenog budzeta
static void upozoriAkoMaloBudzeta(Podaci *podaci, Kampanja *k)
{
    if (imaMaloBudzeta(podaci, k))
    {
        printf("Upozorenje: kampanji \"%s\" je ostalo manje od 10%% nerasporedjenog budzeta.\n", k->naziv);
    }
}


/* ===================== AKCIJE IZ MENIJA ===================== */

// Trazi od korisnika id kampanje. Vraca pokazivac na kampanju ili NULL
static Kampanja *odaberiKampanju(Podaci *podaci, const char *poruka)
{
    int id;
    Kampanja *k;

    if (!unesiBroj(poruka, 1, NAJVECI_ID, &id))
    {
        return NULL;
    }
    k = nadjiKampanju(&podaci->kampanje, id);
    if (k == NULL)
    {
        printf("Kampanja s tim id-om ne postoji.\n");
    }
    return k;
}

// Unos nove kampanje. Nastaje kao nacrt i odmah rezervise sredstva ugovora
static void dodajKampanju(Podaci *podaci)
{
    int ugovorId;
    Klijent *ugovor;
    Kampanja nova = {0};

    printf("\n--- DODAVANJE KAMPANJE ---\n");
    if (!unesiBroj("Id ugovora", 1, NAJVECI_ID, &ugovorId))
    {
        return;
    }
    ugovor = nadjiUgovor(&podaci->klijenti, ugovorId);
    if (ugovor == NULL)
    {
        printf("Ugovor s tim id-om ne postoji.\n");
        return;
    }
    if (ugovor->stanje == UGOVOR_ZATVOREN)
    {
        printf("Ugovor je zatvoren, nova kampanja nije dozvoljena.\n");
        return;
    }

    nova.ugovorId = ugovorId;
    if (!unesiTekst("Naziv kampanje", nova.naziv, DUZINA_TEKSTA) ||
        !unesiTekst("Cilj kampanje", nova.cilj, DUZINA_TEKSTA) ||
        !unesiDatum("Pocetak kampanje", &nova.pocetak) ||
        !unesiDatum("Kraj kampanje", &nova.kraj))
    {
        return;
    }
    if (!provjeriPeriod(podaci, &nova))
    {
        return;
    }
    if (!unesiIznos("Budzet kampanje (KM)", &nova.budzet) || !provjeriBudzet(podaci, &nova))
    {
        return;
    }

    nova.id = sljedeciId(&podaci->kampanje);
    nova.stanje = KAMPANJA_NACRT;
    ispisiKampanju(podaci, &nova);
    if (!potvrdi("Sacuvati nacrt kampanje (d/n)"))
    {
        printf("Unos otkazan.\n");
        return;
    }
    if (!dodajUNiz(&podaci->kampanje, nova))
    {
        printf("Nema vise memorije, kampanja nije dodana.\n");
        return;
    }
    podaci->imaIzmjena = 1;
    printf("Dodana kampanja broj %d. Sredstva su rezervisana.\n", nova.id);
}

// Prikazuje sve kampanje
static void prikaziKampanje(Podaci *podaci)
{
    printf("\n--- SVE KAMPANJE ---\n");
    if (podaci->kampanje.broj == 0)
    {
        printf("Nema unesenih kampanja.\n");
        return;
    }
    for (size_t i = 0; i < podaci->kampanje.broj; i++)
    {
        ispisiRedKampanje(podaci, &podaci->kampanje.niz[i]);
    }
}

// Pretraga po id-u: prikazuje sve podatke o jednoj kampanji
static void pretraziKampanju(Podaci *podaci)
{
    Kampanja *k;

    printf("\n--- PRETRAGA PO ID-U ---\n");
    k = odaberiKampanju(podaci, "Id kampanje");
    if (k != NULL)
    {
        ispisiKampanju(podaci, k);
    }
}

// Unosi novu vrijednost jednog polja u kopiju kampanje i provjerava pravila
static int unesiNovuVrijednost(Podaci *podaci, Kampanja *nova, int izbor)
{
    if (izbor == 1)
    {
        return unesiTekst("Novi naziv", nova->naziv, DUZINA_TEKSTA);
    }
    if (izbor == 2)
    {
        return unesiTekst("Novi cilj", nova->cilj, DUZINA_TEKSTA);
    }
    if (izbor == 3)
    {
        if (!unesiDatum("Novi pocetak", &nova->pocetak) || !unesiDatum("Novi kraj", &nova->kraj))
        {
            return 0;
        }
        return provjeriPeriod(podaci, nova);
    }
    if (!unesiIznos("Novi budzet (KM)", &nova->budzet))
    {
        return 0;
    }
    return provjeriBudzet(podaci, nova);
}

// Izmjena jedne kampanje: prvo se mijenja kopija, pa se prikaze staro i novo
// i tek poslije potvrde kopija zamijeni original
static void izmijeniKampanju(Podaci *podaci)
{
    Kampanja *k;
    Kampanja nova;
    int izbor;

    printf("\n--- IZMJENA KAMPANJE ---\n");
    k = odaberiKampanju(podaci, "Id kampanje koju mijenjate");
    if (k == NULL)
    {
        return;
    }
    if (k->stanje == KAMPANJA_ZAVRSENA)
    {
        printf("Zavrsena kampanja se ne moze mijenjati.\n");
        return;
    }

    printf("1. Naziv\n2. Cilj\n3. Period\n4. Budzet\n");
    if (!unesiBroj("Sta mijenjate", 1, 4, &izbor))
    {
        return;
    }
    nova = *k;
    if (!unesiNovuVrijednost(podaci, &nova, izbor))
    {
        return;
    }

    printf("PRIJE:\n");
    ispisiKampanju(podaci, k);
    printf("POSLIJE:\n");
    ispisiKampanju(podaci, &nova);
    if (!potvrdi("Sacuvati izmjenu (d/n)"))
    {
        printf("Izmjena otkazana.\n");
L        return;
    }
    *k = nova;
    podaci->imaIzmjena = 1;
    printf("Kampanja je izmijenjena.\n");
    upozoriAkoMaloBudzeta(podaci, k);
}

// Ako je kampanja aktivna i nema otvorenih oglasa, nudi zavrsetak umjesto brisanja
static void ponudiZavrsetak(Podaci *podaci, Kampanja *k)
{
    if (k->stanje != KAMPANJA_AKTIVNA)
    {
        printf("Kampanja ostaje u evidenciji.\n");
        return;
    }
    if (brojOtvorenihOglasa(podaci, k->id) > 0)
    {
        printf("Prvo zavrsite ili otkazite oglase, pa kampanju oznacite zavrsenom.\n");
        return;
    }
    if (potvrdi("Oznaciti kampanju zavrsenom umjesto brisanja (d/n)"))
    {
        k->stanje = KAMPANJA_ZAVRSENA;
        podaci->imaIzmjena = 1;
        printf("Kampanja je zavrsena.\n");
    }
}

// Brisanje kampanje: dozvoljeno samo ako nema nijedan povezani oglas
static void obrisiKampanju(Podaci *podaci)
{
    Kampanja *k;
    int brojOglasa;
    size_t indeks;

    printf("\n--- BRISANJE KAMPANJE ---\n");
    k = odaberiKampanju(podaci, "Id kampanje koju brisete");
    if (k == NULL)
    {
        return;
    }
    brojOglasa = brojOglasaKampanje(podaci, k->id);
    if (brojOglasa > 0)
    {
        printf("Brisanje nije moguce: kampanja ima %d povezanih oglasa.\n", brojOglasa);
        ponudiZavrsetak(podaci, k);
        return;
    }

    ispisiKampanju(podaci, k);
    if (!potvrdi("Obrisati kampanju (d/n)"))
    {
        printf("Brisanje otkazano.\n");
        return;
    }
    indeks = (size_t)(k - podaci->kampanje.niz);
    for (size_t i = indeks; i + 1 < podaci->kampanje.broj; i++)
    {
        podaci->kampanje.niz[i] = podaci->kampanje.niz[i + 1];
    }
    podaci->kampanje.broj--;
    podaci->imaIzmjena = 1;
    printf("Kampanja je obrisana.\n");
}

// Aktivira nacrt kampanje
static void aktivirajKampanju(Podaci *podaci)
{
    Kampanja *k;
    Klijent *ugovor;

    printf("\n--- AKTIVACIJA KAMPANJE ---\n");
    k = odaberiKampanju(podaci, "Id kampanje koju aktivirate");
    if (k == NULL)
    {
        return;
    }
    if (k->stanje != KAMPANJA_NACRT)
    {
        printf("Samo nacrt se moze aktivirati.\n");
        return;
    }
    ugovor = nadjiUgovor(&podaci->klijenti, k->ugovorId);
    if (ugovor == NULL || ugovor->stanje == UGOVOR_ZATVOREN)
    {
        printf("Ugovor kampanje ne postoji ili je zatvoren.\n");
        return;
    }
    if (zbirBudzeta(&podaci->kampanje, k->ugovorId) > ugovor->vrijednost)
    {
        printf("Zbir budzeta kampanja prelazi ugovoreni iznos.\n");
        return;
    }

    ispisiKampanju(podaci, k);
    if (!potvrdi("Aktivirati kampanju (d/n)"))
    {
        printf("Aktivacija otkazana.\n");
        return;
    }
    k->stanje = KAMPANJA_AKTIVNA;
    podaci->imaIzmjena = 1;
    printf("Kampanja je aktivirana.\n");
}

// Zavrsava aktivnu kampanju, ali samo kad su svi njeni oglasi zavrseni ili otkazani
static void zavrsiKampanju(Podaci *podaci)
{
    Kampanja *k;
    int otvoreni;

    printf("\n--- ZAVRSETAK KAMPANJE ---\n");
    k = odaberiKampanju(podaci, "Id kampanje koju zavrsavate");
    if (k == NULL)
    {
        return;
    }
    if (k->stanje != KAMPANJA_AKTIVNA)
    {
        printf("Samo aktivna kampanja se moze zavrsiti.\n");
        return;
    }
    otvoreni = brojOtvorenihOglasa(podaci, k->id);
    if (otvoreni > 0)
    {
        printf("Kampanja ima %d oglasa koji nisu zavrseni ni otkazani.\n", otvoreni);
        return;
    }

    ispisiKampanju(podaci, k);
    if (!potvrdi("Zavrsiti kampanju (d/n)"))
    {
        printf("Zavrsetak otkazan.\n");
        return;
    }
    k->stanje = KAMPANJA_ZAVRSENA;
    podaci->imaIzmjena = 1;
    printf("Kampanja je zavrsena.\n");
}

// Prenosi dio budzeta iz jedne aktivne kampanje u drugu (isti ugovor).
// Prvo se izracunaju oba nova iznosa i provjeri sve, pa se tek onda nesto mijenja
static void prenesiSredstva(Podaci *podaci)
{
    Kampanja *od;
    Kampanja *u;
    long iznos;
    long slobodno;
    long noviOd;
    long noviU;

    printf("\n--- PRIJENOS SREDSTAVA ---\n");
    od = odaberiKampanju(podaci, "Id kampanje IZ koje prenosite");
    if (od == NULL)
    {
        return;
    }
    u = odaberiKampanju(podaci, "Id kampanje U koju prenosite");
    if (u == NULL)
    {
        return;
    }
    if (od->id == u->id)
    {
        printf("Odaberite dvije razlicite kampanje.\n");
        return;
    }
    if (od->stanje != KAMPANJA_AKTIVNA || u->stanje != KAMPANJA_AKTIVNA)
    {
        printf("Obje kampanje moraju biti aktivne.\n");
        return;
    }
    if (od->ugovorId != u->ugovorId)
    {
        printf("Prijenos je moguc samo izmedu kampanja istog ugovora.\n");
        return;
    }
    if (!unesiIznos("Iznos prijenosa (KM)", &iznos))
    {
        return;
    }
    if (iznos <= 0)
    {
        printf("Iznos mora biti veci od 0.\n");
        return;
    }

    slobodno = od->budzet - zbirLimita(&podaci->oglasi, od->id);
    if (iznos > slobodno)
    {
        printf("Prijenos odbijen: najvise se moze prenijeti ");
        ispisiIznos(slobodno);
        printf(". Nista nije promijenjeno.\n");
        return;
    }
    noviOd = od->budzet - iznos;
    noviU = u->budzet + iznos;

    printf("PRIJE prijenosa:\n");
    ispisiRedKampanje(podaci, od);
    ispisiRedKampanje(podaci, u);
    printf("Novi budzeti bit ce: ");
    ispisiIznos(noviOd);
    printf(" i ");
    ispisiIznos(noviU);
    printf("\n");
    if (!potvrdi("Izvrsiti prijenos (d/n)"))
    {
        printf("Prijenos otkazan.\n");
        return;
    }

    od->budzet = noviOd;
    u->budzet = noviU;
    podaci->imaIzmjena = 1;
    printf("POSLIJE prijenosa:\n");
    ispisiRedKampanje(podaci, od);
    ispisiRedKampanje(podaci, u);
    upozoriAkoMaloBudzeta(podaci, od);
}

// Izvjestaj: aktivne kampanje kojima je ostalo manje od 10 % nerasporedjenog budzeta
static void izvjestajMaloBudzeta(Podaci *podaci)
{
    int nadjeno = 0;

    printf("\n--- KAMPANJE S MANJE OD 10%% NERASPOREDJENOG BUDZETA ---\n");
    for (size_t i = 0; i < podaci->kampanje.broj; i++)
    {
        if (imaMaloBudzeta(podaci, &podaci->kampanje.niz[i]))
        {
            ispisiRedKampanje(podaci, &podaci->kampanje.niz[i]);
            nadjeno++;
        }
    }
    if (nadjeno == 0)
    {
        printf("Nema takvih kampanja.\n");
    }
}

// Prikazuje kampanje po stanju ili po ugovoru
static void filtrirajKampanje(Podaci *podaci)
{
    int izbor;
    int broj;
    int nadjeno = 0;
    Kampanja *k;

    printf("\n--- FILTRIRANJE KAMPANJA ---\n");
    printf("1. Po stanju\n2. Po ugovoru\n");
    if (!unesiBroj("Izbor", 1, 2, &izbor))
    {
        return;
    }
    if (izbor == 1)
    {
        printf("1. Nacrt\n2. Aktivna\n3. Zavrsena\n");
        if (!unesiBroj("Stanje", 1, 3, &broj))
        {
            return;
        }
    }
    else if (!unesiBroj("Id ugovora", 1, NAJVECI_ID, &broj))
    {
        return;
    }

    for (size_t i = 0; i < podaci->kampanje.broj; i++)
    {
        k = &podaci->kampanje.niz[i];
        if ((izbor == 1 && k->stanje == (StanjeKampanje)(broj - 1)) ||
            (izbor == 2 && k->ugovorId == broj))
        {
            ispisiRedKampanje(podaci, k);
            nadjeno++;
        }
    }
    if (nadjeno == 0)
    {
        printf("Nema kampanja koje odgovaraju izboru.\n");
    }
}

// Vraca 1 ako kampanja a treba doci iza kampanje b
static int trebaZamijeniti(Kampanja *a, Kampanja *b, int kriterij)
{
    if (kriterij == 1)
    {
        return strcmp(a->naziv, b->naziv) > 0;
    }
    return a->budzet < b->budzet;
}

// Sortira kampanje u memoriji (bubble sort): po nazivu ili po budzetu
static void sortirajKampanje(Podaci *podaci)
{
    int kriterij;
    Kampanja pomocna;
    size_t n = podaci->kampanje.broj;
    Kampanja *niz = podaci->kampanje.niz;

    printf("\n--- SORTIRANJE KAMPANJA ---\n");
    if (n == 0)
    {
        printf("Nema kampanja za sortiranje.\n");
        return;
    }
    printf("1. Po nazivu (abecedno)\n2. Po budzetu (od najveceg)\n");
    if (!unesiBroj("Izbor", 1, 2, &kriterij))
    {
        return;
    }

    for (size_t i = 0; i < n; i++)
    {
        for (size_t j = 0; j + 1 < n - i; j++)
        {
            if (trebaZamijeniti(&niz[j], &niz[j + 1], kriterij))
            {
                pomocna = niz[j];
                niz[j] = niz[j + 1];
                niz[j + 1] = pomocna;
            }
        }
    }
    podaci->imaIzmjena = 1;
    prikaziKampanje(podaci);
}


/* ===================== MENI ===================== */

// Glavni meni modula Kampanje i budzeti
void meniKampanje(Podaci *podaci)
{
    int izbor = -1;

    while (izbor != 0)
    {
        printf("\n--- KAMPANJE I BUDZETI (! = odustani) ---\n");
        printf("1. Dodaj kampanju\n");
        printf("2. Prikazi sve kampanje\n");
        printf("3. Pretraga po id-u\n");
        printf("4. Izmijeni kampanju\n");
        printf("5. Obrisi kampanju\n");
        printf("6. Filtriraj kampanje\n");
        printf("7. Sortiraj kampanje\n");
        printf("8. Aktiviraj kampanju\n");
        printf("9. Zavrsi kampanju\n");
        printf("10. Prenesi sredstva izmedu kampanja\n");
        printf("11. Kampanje s manje od 10%% nerasporedjenog budzeta\n");
        printf("0. Nazad na glavni meni\n");

        if (!unesiBroj("Izbor", 0, 11, &izbor))
        {
            izbor = 0;
        }

        switch (izbor)
        {
        case 1:
            dodajKampanju(podaci);
            break;
        case 2:
            prikaziKampanje(podaci);
            break;
        case 3:
            pretraziKampanju(podaci);
            break;
        case 4:
            izmijeniKampanju(podaci);
            break;
        case 5:
            obrisiKampanju(podaci);
            break;
        case 6:
            filtrirajKampanje(podaci);
            break;
        case 7:
            sortirajKampanje(podaci);
            break;
        case 8:
            aktivirajKampanju(podaci);
            break;
        case 9:
            zavrsiKampanju(podaci);
            break;
        case 10:
            prenesiSredstva(podaci);
            break;
        case 11:
            izvjestajMaloBudzeta(podaci);
            break;
        default:
            break;
        }
    }
}