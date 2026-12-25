#ifndef KAMPANJA_H
#define KAMPANJA_H

#include "zajednicko.h"

void meniKampanje(Podaci *podaci);

int ucitajKampanje(ListaKampanja *lista, const char *putanja);
int sacuvajKampanje(ListaKampanja *lista, const char *putanja);

Kampanja *nadjiKampanju(ListaKampanja *lista, int id);

long zbirBudzeta(ListaKampanja *lista, int ugovorId);

#endif
