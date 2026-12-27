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






