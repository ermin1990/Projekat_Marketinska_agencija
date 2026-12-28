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















