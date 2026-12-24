#ifndef UCINAK_H
#define UCINAK_H

#include "zajednicko.h"

void meniUcinak(Podaci *podaci);

typedef struct {
    int oglasPostoji;
    long prethodniTrosak;
    long noviUkupniTrosak;
    long limit;
} ProvjeraTroska;

int ucitajUcinke(ListaUcinaka *lista, const char *putanja);
int sacuvajUcinke(ListaUcinaka *lista, const char *putanja);

ProvjeraTroska provjeriTrosak(Podaci *podaci, int oglasId, Datum datum,
                              int noviBrojKlikova);

long trosakOglasa(Podaci *podaci, int oglasId);

#endif
