#ifndef UNOS_H
#define UNOS_H

#include "zajednicko.h"

int unesiBroj(const char *poruka, int najmanji, int najveci, int *broj);
int unesiIznos(const char *poruka, long *feninzi);
int unesiTekst(const char *poruka, char *tekst, int duzina);
int unesiDatum(const char *poruka, Datum *datum);

int potvrdi(const char *pitanje);

int datumPostoji(Datum datum);

int uporediDatume(Datum prvi, Datum drugi);

void ispisiIznos(long feninzi);
void ispisiDatum(Datum datum);

#endif
