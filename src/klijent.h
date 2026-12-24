#ifndef KLIJENT_H
#define KLIJENT_H

#include "zajednicko.h"

void meniKlijenti(Podaci *podaci);

int ucitajKlijente(ListaKlijenata *lista, const char *putanja);
int sacuvajKlijente(ListaKlijenata *lista, const char *putanja);

Klijent *nadjiUgovor(ListaKlijenata *lista, int id);

#endif
