#ifndef IZVOZ_H
#define IZVOZ_H

#include "zajednicko.h"

/*
 * Glavna funkcija modula za izvoz (poziva se iz main.c, npr. opcija 7).
 * Korisniku nudi odabir formata (TXT/CSV), filtriranje po ciljnoj publici
 * i dostupnosti, sortiranje kopije zapisa po cijeni klika te siguran upis
 * preko privremene datoteke (.tmp) uz očuvanje podataka u memoriji.
 */
void izveziPodatke(Podaci *podaci);

#endif /* IZVOZ_H */