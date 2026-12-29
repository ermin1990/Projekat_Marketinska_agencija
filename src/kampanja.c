#include "kampanja.h"
#include "klijent.h"
#include "oglas.h"
#include "unos.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#define POCETNI KAPACITET 8
#define DUZINA REDA 1024
#define BROJ POLJA 12
#define NAJVECI ID 1000000
#define NAJVECI IZNOS 99999999999L

static const char ZAGLAVLJE[] = 
"id\tugovorID\tnaziv\tcilj\tpocetakDan\tpocetakMjesec\tpocetakGodina\t"
"krajDan\tkrajMjesec\tkrajGodina\tbudzet\tstanje";

/* LISTA KAMPANJA */

static int sljedeciId (ListaKampanja *lista) {

    int najveci = 0; 

    for (size_t i=0; i<lista -> broj; i++) 
    {
        if (lista -> niz[i].id > najveci)
        {
            najveci = lista -> niz[i].id;
        }
    }
    return najveci+1;
}

static int dodajUniz (ListaKampanja *lista, Kampanja zapis)
{
    size_t noviKapacitet; 
    Kampanja *novi; 

    if (lista -> niz == NULL)
    {
        return 0;
    }
    lista -> broj = 0; 
    lista -> kapacitet = POCETNI KAPACITET;
}

if (lista -> broj == lista -> kapacitet)
{
    if (lista -> kapacitet > SIZE_MAX / 2 / sizeof (Kampanja))
    {
        return 0;
    }

    noviKapacitet = lista -> kapacitet * 2;
    novi = realloc (lista -> niz, noviKapacitet * sizeof(Kampanja));
    
    if (novi == NULL)
    {
        return 0;
    }
     lista -> niz = novi;
     lista -> kapacitet = noviKapacitet;
}

    lista -> niz [lista -> broj] = zapis;
    lista -> broj ++;
    return 1;
}

Kampanja *nadjiKampanju (ListaKampanja *lista, int id)
{
    for (size_t i=0; i<lista -> broj; i++)
    {
        if(lista -> niz[i].id == id)
        {
            return &lista -> niz[i];
        }
    }

    return NULL; 
}

//Zbir budzeta svih kampanja jednog ugovora//

long zbirBudzeta (ListaKampanja /lista, int ugovorId)
{
    long zbir = 0;

    for (size_t i=0; i<lista -> broj; i++)
    {
        if (lista -> niz[i].ugovorId == ugovorId)
        {
            zbir += lista -> niz[i].budzet;
        }
    
    }
    return zbir;
}

//Vraca 1 ako su sve kampanje ugovora zavrsene//

int sveKampanjeZavrsene (ListaKampanja *lista, int ugovorId)
{
    for (size_t i=0; i<lista -> broj; i++)
    {
        if (lista -> niz[i].ugovorId == ugovorId && lista -> niz[i].stanje != KAMPANJA_ZAVRSENA)
        {
            return 0;
        }
    }
    return 1;
}


//OSlobadja memoriju niza kampanja//

void oslobodiKampanje (ListaKampanja *lista)
{

    free (lista -> niz);
    lista -> niz = NULL;
    lista -> broj = 0;
    lista -> kapacitet = 0;     

}   

/*----------CITANJE IZ DATOTEKE-----------*/

//Brise znak za novi red s kraja teksta//

static void ukloniNoviRed (char *tekst)
{
    int i = 0; 
    
    while (tekst[i] != '\0' && tekst[i] != '\n' && tekst[i] != '\r')
    {
        i++;
    }   
    tekst[i] = '\0';
}   

//Vraca 1 ako red nije stao u niz//

static int razdvojiRed (char *red, size_t velicina)
{
    size_t duzina = strlen(red);

    return duzina == velicina-1 && red [duzina-1] != '\n';

}

//Razdvaja red u polja po tabulatoru. Vraca koliko ima polja//

static int  razdvojiRed (char *red, char *polja[], int najviseP)
{
    int brojPolja = 1; 

    polja[0]=red; 

    for (int i=0; red[i] !='\0'; i++)
    {
        if (red[i] == '\t')
        {
            red[i] = '\0';
            if (brojPolja < najviseP)
            {
                polja[brojPolja] = &red[i+1];
            }
            brojPolja++;

            }
        }
        return brojPolja;
    }
    
//Pretvara tekst u cijeli broj i provjerava raspon. Vraca 1 ako je sve u redu, 0 ako nije//

static int procitajBroj (const char *tekst, long najmanji, long najveci, long *broj)
{
    char *kraj; 
    long vrijednost; 

    if (tekst[0] == '\0')
    {
        return 0;
    }

    vrijednost = strtol (tekst, &kraj, 10);

    if (*kraj != '\0' || vrijednost < najmanji || vrijednost > najveci)
    {
        return 0;
    }   

    *broj = vrijednost; 
    return 1;
}

//Cita datum iz tri polja (dan, mjesec, godina). Vraca 1 ako datum postoji//

static int procitajDatum(const char *dan, const char *mjesec, const char *godina, Datum *datum)
{
     long d, m, g; 

     if(!procitajBroj(dan, 1, 31, &d) || !procitajBroj(mjesec, 1, 12, &m) || !procitajBroj(godina, 1900, 2100, &g))
     {
        return 0;
     }

     datum -> dan = (int)d; 
     datum -> mjesec = (int)m; 
     datum -> godina = (int)g;
     return datumPostoji(*datum);
}

//Kopira tekst u niz znakova. Vraca 0 ako je tekst prazan ili predug//

if (strlen(izvor) == 0 || strlen(izvor) >= DUZINA_TEKSTA)
{
    return 0;
}
strncpy (odrediste, izvor, DUZINA_TEKSTA - 1);
odrediste[DUZINA_TEKSTA - 1] = '\0';
return 1;
}

//Pretvara jedan red datoteke u kampanju. Vraca NULL ako je red ispravan//

static const char *pretvoriRed (char *red, Kampanja *k)
{
    char *polja [BROJ_POLJA];
    long b;

    if (razdvojiRed(red, polja, BROJ_POLJA) != BROJ_POLJA)
    {
        return "Pogresan broj polja";
    }

    if (!procitajBroj(polja[0], 1, NAJVECI_ID, &b))
    {
        return "Pogresan id kampanje";
    }

    k->id = (int)b;

    if (!procitajBroj(polja[1], 1, NAJVECI_ID, &b))
    {
        return "Neispravan id ugovora";
    }

    k->ugovorId = (int)b; 

    if (!kopirajTekst (polja[2], k->naziv))
    {
        return "Naziv je prazan ili predug"
    }

    if (!kopirajTekst(polja[3], k->cilj))
    {
        return "Cilj je prazan ili predug";
    }

    if (!procitajDatum(polja[4], polja[5], polja[6], &k->pocetak))
    {
        return "Neispravan datum pocetka";
    }

    if (!procitajDatum(polja[7], polja[8], polja[9], &k->kraj))
    {
        return "Neispravan datum kraja";
    }

    if (uporediDatume(k->pocetak, k->kraj) > 0)
    {
        return "Kraj kampanje je prije pocetka";
    }

    if (!procitajBroj (polja[10], 0, NAJVECI_IZNOS, &b))
    {
        return "Neispravan budzet"; 
    }

    k->budzet = b; 

    if (!procitajBroj(polja[11], 0, 2, &b))
    {
        return "Neispravno stanje kampanje";
    }

    k->stanje = (StanjeKampanje)b; 
    return NULL; 
}


// Cita sve redove s kampanjama. Za svaki neispravan red ispise broj reda. Vraca broj gresaka//

static int ucitajRedove (FILE *datoteka, ListaKampanja *lista)
{
    char red[DUZINA_REDA];
    Kampanja k={0};
    const char *greska;
    int brojReda = 1;
    int brojGresaka = 0;
    int znak; 

    while (fgets (red, sizeof(red), datoteka) != NULL)
    {
        brojReda++;
        if (redJePredug (red, sizeof(red)))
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
            ukloniNoviRed (red);
            greska = pretvoriRed (red, &k);

            if (greska == NULL && nadjiKampanju (lista, k.id) != NULL)
            {
                greska = "id kampanje vec postoji";
            }

            if (greska == NULL && !dodajUniz (lista, k))
            {
                greska = "nema dovoljno memorije";
            }
        }

        if (greska !=NULL)
        {
            printf ("Greska u redu %d: %s\n", brojReda, greska);
            brojGresaka++;  
        }
    }
    return brojGresaka; 
        }

        //Ucitava kampanje iz datoteke. Ako datoteka ne postoji, pravi praznu//
        //Ako ima ijedan neispravan red, ne ucitava nista i ne dira datoteku. Vraca 1 ako je uspjelo//

        int ucitajKampanje (ListaKampanja *lista, const char *putanja)
        {
            FILE *datoteka = fopen (putanja, "r");
            char red[DUZINA_REDA];
            int brojGresaka; 

            lista->broj = 0; 
            if (datoteka == NULL)
            {
                printf("Datoteka %s ne postoji, kreiram praznu. \n", putanja);
                return sacuvajKampanje(lista, putanja);
            }

            if (fgets (red, sizeof(red), datoteka) == NULL)
            {
                fclose(datoteka);
                return 1;
            }

        ukloniNoviRed(red);
        if (strcmp(red, ZAGLAVLJE) != 0)
        {
            printf("Datoteka %s nema ispravno zaglavlje. \n", putanja);
            fclose(datoteka);
            return 0;
        }

        brojGresaka = ucitajRedove(datoteka, lista);
            fclose(datoteka);

            if (brojGresaka > 0)
            {
                printf("Datoteka %s sadrzi %d gresaka, necu ucitati nista. \n", putanja, brojGresaka);
                lista->broj = 0; 
                return 0;
            }
            return 1;
        }

        /*-------SPREMANJE U DATOTEKU---------*/

        //Sprema kampanje prvo u privremenu datoteku (.tmp) pa je tek onda preimenuje. 
        //AKo spremanje ne uspije, stara datoteka ostaje netaknuta. Vraca 1 ako je uspjelo

        int sacuvajKampanje(ListaKampanja *lista, const char *putanja)
        {
            char privremena[256];
            FILE *datoteka;
            int uspjelo = 1; 

            if (strlen(putanja) > 200)
            {
                printf("Putanja je preduga. \n");
                return 0;
            }

            strcpy(privremena, putanja);
            strcat(privremena, ".tmp");

            datoteka = fopen (privremena, "w");
            if (datoteka == NULL)
            {
                printf("Greska: ne mogu otvoriti privremenu datoteku %s za pisanje (provjeri folder i dozvole).\n", privremena);
                return 0;
            }

            if(fprintf(datoteka, "%s\n", ZAGLAVLJE) < 0)
            {
                uspjelo = 0;
            }
            for (size_t i=0; i<lista->broj; i++)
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

            if (fclose(datoteka) !=0)
            {
                uspjelo = 0; 
            }
            if (uspjelo && rename(privremena, putanja) !=0)
            {
                uspjelo = 0;
            }

            if (!uspjelo)
            {
                remove(privremena);
                printf("Greska: Kampanje nisu spremljene.\n");
                return 0;
            }
            return 1;
        }

        /*-------OGLASI KAMPANJE-----------*/

        //Broj svih oglasa koji pripadaju kampanji//

        static int brojOglasaKampanje(Podaci *podaci, int kampanjaId)
        {
            int broj = 0; 
            
            for (size_t i=0; i<podaci -> oglasi.broj; i++)
            {
                if ( podaci -> oglasi.niz[i].kampanjaId == kampanjaId)
                {
                    broj++;
                }
            }
            return broj;
        }

     //Broj oglasa kampanje koji nisu ni zavrseni ni otkazani//
     
     static int brojOtvorenihOglasa(Podaci *podaci, int kampanjaId)
     {
        int broj = 0;

        for (size_t i=0; i<podaci->oglasi.broj; i++)
        {
            Oglas *o = &podaci -> oglasi.niz[i];
            if (o->kampanjaId == kampanjaId && (o->stanje == OGLAS_PLANIRAN || o->stanje == OGLAS_AKTIVAN))
            {
                broj++;
            }
        }
    return broj; 
}

//Vraca 1 ako svi oglasi kampanje (osim otkazanih) ostaju unutar novog perioda//

static int oglasiSuUnutarPerioda (Podaci *podaci, int kampanjaId, Datum pocetka, Datum kraja)
{
    for (size_t i=0; i<podaci->oglasi.broj; i++)
    {
        Oglas *o = &podaci -> oglasi.niz[i];
        if (o -> kampanjaId == kampanjaId && o -> stanje != OGLAS_OTKAZAN)
    }
if (uporediDatume(o -> pocetak, pocetak) < 0 || uporediDatume (o->kraj, kraj) > 0)
{
    printf("Oglas %d bi izasao iz perioda kampanje.\n", o->id);
    return 0;
}
}
}
return 1;
}







    

























