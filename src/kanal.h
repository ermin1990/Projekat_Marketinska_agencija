#ifndef KANAL_H
#define KANAL_H

#include "zajednicko.h"

/* Kanali i cjenovnici
 * Zadužena osoba: Suljo Ćatić */

void meniKanali(Podaci *podaci);

int ucitajKanale(ListaKanala *lista, const char *putanja);
int sacuvajKanale(ListaKanala *lista, const char *putanja);

/* Vraća posljednju cijenu kanala koja važi na zadani datum
 * ili NULL ako kanal tada nema cijenu. */
Kanal *nadjiCijenu(ListaKanala *lista, int sifraKanala, Datum datum);

#endif
