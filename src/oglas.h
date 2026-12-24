#ifndef OGLAS_H
#define OGLAS_H

#include "zajednicko.h"

/* Oglasi i plan objava
 * Zadužena osoba: Kenan Gurda */

void meniOglasi(Podaci *podaci);

int ucitajOglase(ListaOglasa *lista, const char *putanja);
int sacuvajOglase(ListaOglasa *lista, const char *putanja);

/* Vraća pokazivač na oglas ili NULL ako ne postoji. */
Oglas *nadjiOglas(ListaOglasa *lista, int id);

/* Sabira limite svih oglasa jedne kampanje, osim otkazanih. */
long zbirLimita(ListaOglasa *lista, int kampanjaId);

#endif
