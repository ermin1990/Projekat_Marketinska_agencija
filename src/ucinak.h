#ifndef UCINAK_H
#define UCINAK_H

#include "zajednicko.h"

/* Dnevni učinak oglasa
 * Zadužena osoba: Muamer Kuralić */

void meniUcinak(Podaci *podaci);

/* Rezultat funkcije provjeriTrosak. Svi iznosi su u feninzima. */
typedef struct {
    int oglasPostoji;               /* 1 = oglas je pronađen, 0 = nije */
    long prethodniTrosak;           /* raniji trošak za taj dan */
    long noviUkupniTrosak;          /* ukupni trošak oglasa nakon izmjene */
    long limit;                     /* dozvoljeni limit oglasa */
} ProvjeraTroska;

int ucitajUcinke(ListaUcinaka *lista, const char *putanja);
int sacuvajUcinke(ListaUcinaka *lista, const char *putanja);

/* Samo računa i ništa ne mijenja. Unos je dozvoljen ako
 * noviUkupniTrosak nije veći od limita. */
ProvjeraTroska provjeriTrosak(Podaci *podaci, int oglasId, Datum datum,
                              int noviBrojKlikova);

/* Ukupni dosadašnji trošak jednog oglasa. */
long trosakOglasa(Podaci *podaci, int oglasId);

#endif
