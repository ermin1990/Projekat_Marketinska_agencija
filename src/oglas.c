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
//pronalazk cijene klik
long kgCijena(Podaci *podaci, int sifra, Datum pocetak, int ponuda) {
    ListaKanala kanali = (*podaci).kanali;
    int datumOglasa = kgDatum(pocetak);
    int datumCijene = 0;
    int zadnjiDatum = 0;
    int dostupanTada = 0;
    int dostupanSada = 0;
    long cijena = 0;

    for (size_t i = 0; i < kanali.broj; i++) {
        Kanal kanal = kanali.niz[i];
        if (kanal.sifraKanala != sifra) {
            continue;
        }
        int datum = kgDatum(kanal.datumPrimjene);
        if (datum > zadnjiDatum) {
            zadnjiDatum = datum;
            dostupanSada = kanal.dostupan;
        }
        if (datum <= datumOglasa && datum > datumCijene) {
            datumCijene = datum;
            cijena = kanal.cijenaKlika;
            dostupanTada = kanal.dostupan;
        }
    }

    //dostupnost kanala
    if (ponuda == 1 && (dostupanTada == 0 || dostupanSada == 0)) {
        return 0;
    }
    return cijena;
}
//pronalazk prvog ucimka kanala
static Ucinak *prviUcinak(Podaci *podaci, int id) {
    ListaUcinaka ucinci = (*podaci).ucinci;
    for (size_t i = 0; i < ucinci.broj; i++) {
        if (ucinci.niz[i].oglasId == id) {
            return &ucinci.niz[i];
        }
    }
    return NULL;
}
//zajednicko funkcija trosak
#if !defined(TIMSKI_TROSAK) && defined(__APPLE__) && defined(__clang)

extern ProvjeraTroska provjeriTrosak(Podaci *, int, Datum, int)__attribute__((weak_import));

#define KG_OPCIONI_TROSAK

#elif !defined(TIMSKI_TROSAK) && defined(__ELF__) && (defined(__GNUC__) || defined(__clang__))

#pragma weak provjeriTrosak
#define KG_OPCIONI_TROSAK

#endif

//potrisnja oglasa
static long potrosnja(Podaci *podaci, Oglas oglas){
    Ucinak *ucinak=prviUcinak(podaci, oglas.id);

    if(ucinak == NULL){
        return 0;
    }
    #if defined(TIMSKI_TROSAK) || defined(KG_OPCIONI_TROSAK)

    #ifdef KG_OPCIONI_TROSAK
    if(provjeriTrosak !=NULL)
    #endif
    {
        ProvjeraTroska t=provjeriTrosak(podaci, oglas.id, (*ucinak).datum, (*ucinak).klikovi);
        if(!t.oglasPostoji || t.noviUkupniTrosak<0) return -1;

        return t.noviUkupniTrosak;
    }
    #endif
#ifndef TIMSKI_TROSAK
    //obracun potrosnje
    long zbir = 0;
    for (size_t i = 0; i < (*podaci).ucinci.broj; i++) {
        Ucinak dnevni = (*podaci).ucinci.niz[i];
        if (dnevni.oglasId != oglas.id) {
            continue;
        }
        if (dnevni.klikovi > (LONG_MAX - zbir) / oglas.cijenaKlika) {
            return -1;
        }
        zbir += dnevni.klikovi * oglas.cijenaKlika;
    }
    return zbir;
#endif
}
//iznos u km
static void ispisiKM(long feninzi) {
    printf("%ld,%02ld KM", feninzi / 100, feninzi % 100);
}
//razlog odbija
static int odbij(const char *razlog) {
    puts(razlog);
    return 0;
}




