#include "oglas.h"
#include "provjera.h"
#include "ucinak.h"
#include "unos.h"

#include <stdio.h>
#include <stdlib.h>
#include <limits.h>
#include <string.h>
#include <time.h>

//pretraga ad po id
Oglas *nadjiOglas(ListaOglasa *lista, int id){
    ListaOglasa oglasi = *lista;
    for(size_t i=0; i<oglasi.broj; i++){
        if(oglasi.niz[i].id==id){
            return &oglasi.niz[i];
        }
    }


    return NULL;
}
//sabiranje limita og
static long saberiLimite(ListaOglasa lista, int kampanjaId, int preskociId){

    long zbir=0;
    for(size_t i=0; i<lista.broj; i++){
        Oglas oglas=lista.niz[i];

        if(oglas.kampanjaId != kampanjaId){
            continue;
        }
        if(oglas.stanje == OGLAS_OTKAZAN){
            continue;
        }
        if(oglas.id == preskociId){
            continue;
        }
        if(oglas.limit> LONG_MAX - zbir){
            return -1;
        }
        zbir= zbir+oglas.limit;
    }
    return zbir;
}
//ukupno limit ad 1 kampanje
long zbirLimita(ListaOglasa *lista, int kampanjaId){
    return saberiLimite(*lista, kampanjaId, 0);
}
//pretraga po id
static Kampanja *kampanja(Podaci *podaci, int id){
    ListaKampanja kampanje=(*podaci).kampanje;

    for(size_t i=0; i<kampanje.broj; i++){
        if(kampanje.niz[i].id == id){
            return &kampanje.niz[i];
        }
    }
    return NULL;
}



