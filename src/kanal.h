#ifndef KANAL_H
#define KANAL_H

#include "zajednicko.h"

void meniKanali(Podaci *podaci);

int ucitajKanale(ListaKanala *lista, const char *putanja);
int sacuvajKanale(ListaKanala *lista, const char *putanja);

Kanal *nadjiCijenu(ListaKanala *lista, int sifraKanala, Datum datum);

#endif
