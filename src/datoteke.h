#ifndef DATOTEKE_H
#define DATOTEKE_H

#include "zajednicko.h"

/* Učitavanje i spremanje svih podataka
 * Zadužena osoba: Ermin Selimović
 *
 * Ove funkcije redom pozivaju funkcije ucitaj... i sacuvaj... iz modula. */

int ucitajSve(Podaci *podaci);
int sacuvajSve(Podaci *podaci);
void oslobodiSve(Podaci *podaci);

#endif
