#ifndef PROVJERA_H
#define PROVJERA_H

#include "zajednicko.h"

void provjeriDatoteke(Podaci *podaci);

int kgDatum(Datum d);
int kgBroj(const char *s, long min, long max, long *rez);
int kgTekst(const char *s);
int kgUcitaj(Podaci *p);
void kgOslobodi(Podaci *p);
int kgDodaj(ListaOglasa *I, Oglas o);
int kgPotvrdi(ListaOglasa *I, Oglas o, const char *radnja, int brisi);
int kgId(ListaOglasa *I);
int kgProvjeri(Podaci *p);
long kgCijena(Podaci *p, int sifra, Datum d, int ponuda);
int kgPravila(Podaci *p, Oglas o);
int kgDan(long n);
#endif
