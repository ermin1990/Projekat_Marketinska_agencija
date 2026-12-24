#ifndef UNOS_H
#define UNOS_H

#include "zajednicko.h"

/* Zajedničke funkcije za unos
 * Zadužena osoba: Damir Kanić
 *
 * Funkcije za unos ponavljaju pitanje dok unos nije ispravan.
 * Vraćaju 1 ako je podatak unesen, a 0 ako je korisnik odustao. */

int unesiBroj(const char *poruka, int najmanji, int najveci, int *broj);
int unesiIznos(const char *poruka, long *feninzi);
int unesiTekst(const char *poruka, char *tekst, int duzina);
int unesiDatum(const char *poruka, Datum *datum);

/* Vraća 1 za odgovor "d", a 0 za odgovor "n". */
int potvrdi(const char *pitanje);

/* Vraća 1 ako datum postoji u kalendaru, inače 0. */
int datumPostoji(Datum datum);

/* Vraća -1 ako je prvi datum raniji, 0 ako su isti, 1 ako je kasniji. */
int uporediDatume(Datum prvi, Datum drugi);

void ispisiIznos(long feninzi);     /* 4000 ispisuje kao 40,00 KM */
void ispisiDatum(Datum datum);      /* ispisuje kao 12.05.2027. */

#endif
