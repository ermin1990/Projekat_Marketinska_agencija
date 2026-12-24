#ifndef KAMPANJA_H
#define KAMPANJA_H

#include "zajednicko.h"

/* Kampanje i budžeti
 * Zadužena osoba: Damir Kanić */

void meniKampanje(Podaci *podaci);

int ucitajKampanje(ListaKampanja *lista, const char *putanja);
int sacuvajKampanje(ListaKampanja *lista, const char *putanja);

/* Vraća pokazivač na kampanju ili NULL ako ne postoji. */
Kampanja *nadjiKampanju(ListaKampanja *lista, int id);

/* Sabira budžete svih kampanja jednog ugovora. */
long zbirBudzeta(ListaKampanja *lista, int ugovorId);

#endif
