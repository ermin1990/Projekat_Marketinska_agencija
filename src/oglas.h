#ifndef OGLAS_H
#define OGLAS_H

#include "zajednicko.h"

void meniOglasi(Podaci *podaci);

int ucitajOglase(ListaOglasa *lista, const char *putanja);
int sacuvajOglase(ListaOglasa *lista, const char *putanja);

Oglas *nadjiOglas(ListaOglasa *lista, int id);

long zbirLimita(ListaOglasa *lista, int kampanjaId);

#endif
