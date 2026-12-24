#ifndef KLIJENT_H
#define KLIJENT_H

#include "zajednicko.h"

/* Klijenti i ugovori
 * Zadužena osoba: Ermin Selimović */

void meniKlijenti(Podaci *podaci);

int ucitajKlijente(ListaKlijenata *lista, const char *putanja);
int sacuvajKlijente(ListaKlijenata *lista, const char *putanja);

/* Vraća pokazivač na ugovor ili NULL ako ne postoji. */
Klijent *nadjiUgovor(ListaKlijenata *lista, int id);

#endif
